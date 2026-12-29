#!/usr/bin/env python3
"""NOT_FROM_ORIGINAL_SOURCE build tooling: compile a small resource script to the COFF object that
RC.EXE + CVTRES.EXE 7.1 would hand LINK (the Visual C++ Toolkit 2003 has neither tool).

usage: rsrc-coff.py SCRIPT.rc RESOURCE_DIR OUT.obj

Supported script subset (all the engine needs):
    LANGUAGE <primary>, <sub>            numeric, e.g. LANGUAGE 9, 1
    <id> ICON "<file.ico>"               RT_GROUP_ICON <id>; each image becomes RT_ICON 1..n
    STRINGTABLE BEGIN <id> "<text>" ... END

Layout follows CVTRES: .rsrc$01 holds the directory tree (types, then names, then languages, each
level sorted by id) and the data entries in tree order; .rsrc$02 holds the resource data in script
order (icon images, group icon, string blocks), each padded to 8 bytes. Data-entry RVAs are
IMAGE_REL_I386_DIR32NB relocations against the .rsrc$02 section symbol.
"""
import os
import shlex
import struct
import sys

RT_ICON, RT_STRING, RT_GROUP_ICON = 3, 6, 14
SCN_DATA_READ = 0x40000040
ALIGN_4, ALIGN_16 = 0x00300000, 0x00500000


def parse(path, resdir):
    lang = 0x409
    items = []          # (type, id, lang, bytes) in script (data) order
    strings = {}
    icon_next = 1
    text = ''.join(l for l in open(path, encoding='ascii') if not l.lstrip().startswith('//'))
    toks = shlex.split(text, posix=True)
    i = 0
    while i < len(toks):
        t = toks[i]
        if t == 'LANGUAGE':
            prim = int(toks[i + 1].rstrip(','), 0)
            sub = int(toks[i + 2], 0)
            lang = (sub << 10) | prim
            i += 3
        elif t == 'STRINGTABLE':
            assert toks[i + 1] == 'BEGIN'
            i += 2
            while toks[i] != 'END':
                strings[int(toks[i], 0)] = (toks[i + 1], lang)
                i += 2
            i += 1
        elif i + 2 < len(toks) and toks[i + 1] == 'ICON':
            gid = int(t, 0)
            ico = open(os.path.join(resdir, toks[i + 2]), 'rb').read()
            _, kind, count = struct.unpack_from('<HHH', ico, 0)
            assert kind == 1
            group = struct.pack('<HHH', 0, 1, count)
            for k in range(count):
                w, h, colors, res, planes, bits, size, off = struct.unpack_from('<BBBBHHII', ico, 6 + 16 * k)
                image = ico[off:off + size]
                bih_planes, bih_bits = struct.unpack_from('<HH', image, 12)
                items.append((RT_ICON, icon_next, lang, image))
                group += struct.pack('<BBBBHHIH', w, h, colors, res, bih_planes, bih_bits, size, icon_next)
                icon_next += 1
            items.append((RT_GROUP_ICON, gid, lang, group))
            i += 3
        else:
            sys.exit('unsupported resource statement near: ' + ' '.join(toks[i:i + 4]))
    blocks = {}
    for sid, (text, slang) in strings.items():
        blocks.setdefault(((sid >> 4) + 1, slang), {})[sid & 15] = text
    for (bid, slang), entries in sorted(blocks.items()):
        data = b''
        for k in range(16):
            s = entries.get(k, '').encode('utf-16le')
            data += struct.pack('<H', len(s) // 2) + s
        items.append((RT_STRING, bid, slang, data))
    return items


def build(items):
    tree = {}
    for n, (typ, rid, lang, _) in enumerate(items):
        tree.setdefault(typ, {}).setdefault(rid, {})[lang] = n
    dirsize = lambda n: 16 + 8 * n
    # Offsets: root, then every type's name directory, then every language directory, then data entries.
    types = sorted(tree)
    off = dirsize(len(types))
    name_off = {}
    for t in types:
        name_off[t] = off
        off += dirsize(len(tree[t]))
    lang_off = {}
    for t in types:
        for r in sorted(tree[t]):
            lang_off[(t, r)] = off
            off += dirsize(len(tree[t][r]))
    entry_off = {}
    for t in types:
        for r in sorted(tree[t]):
            for l in sorted(tree[t][r]):
                entry_off[tree[t][r][l]] = off
                off += 16
    data_off = []
    d = 0
    for item in items:
        data_off.append(d)
        d += (len(item[3]) + 7) & ~7
    r1 = bytearray(off)
    hdr = lambda n: struct.pack('<IIHHHH', 0, 0, 0, 0, 0, n)
    r1[0:16] = hdr(len(types))
    for k, t in enumerate(types):
        struct.pack_into('<II', r1, 16 + 8 * k, t, 0x80000000 | name_off[t])
        r1[name_off[t]:name_off[t] + 16] = hdr(len(tree[t]))
        for j, r in enumerate(sorted(tree[t])):
            struct.pack_into('<II', r1, name_off[t] + 16 + 8 * j, r, 0x80000000 | lang_off[(t, r)])
            lo = lang_off[(t, r)]
            r1[lo:lo + 16] = hdr(len(tree[t][r]))
            for m, l in enumerate(sorted(tree[t][r])):
                struct.pack_into('<II', r1, lo + 16 + 8 * m, l, entry_off[tree[t][r][l]])
    relocs = []
    for n, item in enumerate(items):
        eo = entry_off[n]
        struct.pack_into('<IIII', r1, eo, data_off[n], len(item[3]), 0, 0)
        relocs.append(eo)
    r2 = bytearray()
    for item in items:
        r2 += item[3] + b'\0' * (((len(item[3]) + 7) & ~7) - len(item[3]))
    return bytes(r1), bytes(r2), relocs


def coff(r1, r2, relocs):
    nsec = 2
    hdr_size = 20 + 40 * nsec
    o1 = hdr_size
    o1r = o1 + len(r1)
    o2 = o1r + 10 * len(relocs)
    sym = o2 + len(r2)
    syms = b''
    # Section symbols with auxiliary section-definition records.
    for name, sec, size, nrel in ((b'.rsrc$01', 1, len(r1), len(relocs)), (b'.rsrc$02', 2, len(r2), 0)):
        syms += struct.pack('<8sIhHBB', name, 0, sec, 0, 3, 1)
        syms += struct.pack('<IHHIHBB2x', size, nrel, 0, 0, 0, 0, 0)
    # CVTRES 7.1 objects carry @comp.id 0x5e/3052, which LINK counts in the Rich header.
    syms += struct.pack('<8sIhHBB', b'@comp.id', (0x5e << 16) | 3052, -1, 0, 3, 0)
    out = struct.pack('<HHIIIHH', 0x14c, nsec, 0, sym, 5, 0, 0)
    out += struct.pack('<8sIIIIIIHHI', b'.rsrc$01', 0, 0, len(r1), o1, o1r, 0, len(relocs), 0, SCN_DATA_READ | ALIGN_4)
    out += struct.pack('<8sIIIIIIHHI', b'.rsrc$02', 0, 0, len(r2), o2, 0, 0, 0, 0, SCN_DATA_READ | ALIGN_16)
    out += r1
    for eo in relocs:
        out += struct.pack('<IIH', eo, 2, 7)    # IMAGE_REL_I386_DIR32NB against symbol 2 (.rsrc$02)
    out += r2 + syms + struct.pack('<I', 4)
    return out


def main():
    script, resdir, out = sys.argv[1:4]
    r1, r2, relocs = build(parse(script, resdir))
    open(out, 'wb').write(coff(r1, r2, relocs))


if __name__ == '__main__':
    main()
