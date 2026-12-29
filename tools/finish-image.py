#!/usr/bin/env python3
"""NOT_FROM_ORIGINAL_SOURCE build tooling: give a linked image the original build's metadata.

usage: finish-image.py METADATA.txt LINKED OUTPUT

LINK 7.10 stamps the current time and a random debug ID into every image, and its hidden Rich header
counts the exact objects and import libraries of the link. No source or option reproduces those, so
they are written here from modules/<module>/config/image.txt. Nothing else is touched: code, data,
relocations, resources and section layout are the linker's own.

    timestamp <UTC time>            COFF header and debug directory
    export-timestamp <UTC time>     export directory (DLLs): when the .def file was processed
    debug-id <GUID> <age>           CodeView record of the PDB
    pe-offset <offset>              start of the PE header (padding after the Rich header)
    rich <product> <build> <count>  one Rich header record, in order; the checksum is computed
    hint <dll> <function> <hint>    import hint of a library version we do not have
"""
import calendar
import struct
import sys
import time
import uuid

RICH_START = 0x80
MASK = 0xffffffff


def rol(value, count):
    count &= 31
    return ((value << count) | (value >> (32 - count))) & MASK if count else value & MASK


def seconds(text):
    return calendar.timegm(time.strptime(text, '%Y-%m-%dT%H:%M:%SZ'))


def rich_header(dos, records):
    """The linker's checksum covers the DOS header (without e_lfanew) and every record."""
    key = RICH_START
    for i, byte in enumerate(dos):
        if not 0x3c <= i < 0x40:
            key += rol(byte, i)
    for ident, count in records:
        key += rol(ident, count)
    key &= MASK
    words = [0x536e6144, 0, 0, 0]
    for record in records:
        words += record
    return b''.join(struct.pack('<I', w ^ key) for w in words) + b'Rich' + struct.pack('<I', key)


class Image:
    def __init__(self, data):
        self.data = bytearray(data)
        self.pe = self.u32(0x3c)
        if data[:2] != b'MZ' or data[self.pe:self.pe + 4] != b'PE\0\0':
            sys.exit('not a PE image')
        self.optional = self.pe + 24
        self.table = self.optional + self.u16(self.pe + 20)
        self.headers_end = self.table + 40 * self.u16(self.pe + 6)

    def u16(self, at):
        return struct.unpack_from('<H', self.data, at)[0]

    def u32(self, at):
        return struct.unpack_from('<I', self.data, at)[0]

    def put(self, at, fmt, *values):
        struct.pack_into(fmt, self.data, at, *values)

    def directory(self, index):
        return self.u32(self.optional + 96 + 8 * index), self.u32(self.optional + 100 + 8 * index)

    def offset(self, rva):
        for at in range(self.table, self.headers_end, 40):
            size, start, raw = self.u32(at + 16), self.u32(at + 12), self.u32(at + 20)
            if start <= rva < start + size:
                return raw + rva - start
        sys.exit('RVA %#x is in no section' % rva)

    def string(self, at):
        return self.data[at:self.data.index(0, at)].decode('ascii')

    def imports(self):
        """Yields (dll, function, offset of the hint) for every import by name."""
        at = self.offset(self.directory(1)[0])
        while self.u32(at + 12):
            dll = self.string(self.offset(self.u32(at + 12))).lower()
            thunk = self.offset(self.u32(at))
            while self.u32(thunk):
                if not self.u32(thunk) & 0x80000000:
                    hint = self.offset(self.u32(thunk))
                    yield dll, self.string(hint + 2), hint
                thunk += 4
            at += 20


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    fields, rich, hints = {}, [], {}
    for line in open(sys.argv[1]):
        words = line.split('#')[0].split()
        if not words:
            continue
        if words[0] == 'rich':
            rich.append((int(words[1], 0) << 16 | int(words[2]), int(words[3])))
        elif words[0] == 'hint':
            hints[words[1].lower(), words[2]] = int(words[3])
        else:
            fields[words[0]] = words[1:]
    image = Image(open(sys.argv[2], 'rb').read())

    stamp = seconds(fields['timestamp'][0])
    image.put(image.pe + 8, '<I', stamp)
    if image.directory(0)[1]:
        image.put(image.offset(image.directory(0)[0]) + 4, '<I', seconds(fields['export-timestamp'][0]))
    rva, size = image.directory(6)
    guid, age = uuid.UUID(fields['debug-id'][0]).bytes_le, int(fields['debug-id'][1])
    for at in range(image.offset(rva), image.offset(rva) + size, 28):
        image.put(at + 4, '<I', stamp)
        if image.u32(at + 12) == 2:
            record = image.u32(at + 24)
            if image.data[record:record + 4] != b'RSDS':
                sys.exit('unexpected CodeView record')
            image.put(record + 4, '<16sI', guid, age)

    for dll, function, at in image.imports():
        if (dll, function) in hints:
            image.put(at, '<H', hints.pop((dll, function)))
    if hints:
        sys.exit('imports not found: %s' % sorted(hints))

    # The PE header moves with the length of the padding before it; section data does not.
    pe_offset = int(fields['pe-offset'][0], 0)
    header = bytes(image.data[image.pe:image.headers_end])
    room = min(image.u32(at + 20) for at in range(image.table, image.headers_end, 40) if image.u32(at + 20))
    front = bytes(image.data[:RICH_START]) + rich_header(image.data[:RICH_START], rich)
    if len(front) > pe_offset or pe_offset + len(header) > room or any(image.data[image.headers_end:room]):
        sys.exit('headers do not fit')
    front = front.ljust(pe_offset, b'\0') + header
    image.data[:room] = front.ljust(room, b'\0')
    image.put(0x3c, '<I', pe_offset)
    with open(sys.argv[3], 'wb') as out:
        out.write(image.data)


if __name__ == '__main__':
    main()
