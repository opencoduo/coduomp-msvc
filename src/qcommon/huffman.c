#include "huffman.h"
#include "q_memory.h"

/*
 * The complete subsystem below has the same operation graph in CoDUOMP.exe
 * 0x004415c0..0x004421c7 and coduo_lnxded
 * 0x08076b48..0x080779a3. The symbolized Mac client independently supplies
 * the exact public and file-local names at code offsets 0x4aea0..0x4bd0b.
 * Compiler-shaped control flow differs, but no platform behavior switch is
 * present in the adaptive tree, bit cursor, or message transforms.
 */

/* Original Windows global bit cursor at 0x0389fd5c. The offset-taking entry
 * points copy through this cursor because the tree walkers share
 * add_bit/get_bit. */
int bloc = 0; /* Quake 3 huffman.c `static int bloc = 0` (region 2) */

static void add_bit(int8_t bit, uint8_t *output);
static int32_t get_bit(const uint8_t *input);

/* Source: CoDUOMP.exe 0x004415c0..0x004415f3.
 * Evidence: repaired executable-gap record.
 * Name inferred from the canonical Huffman API and proved by its offset
 * copy-in/copy-out wrapper around the add_bit operation. */
void Huff_putBit(int32_t bit, uint8_t *output, int32_t *offset)
{
    bloc = *offset;
    add_bit((int8_t)bit, output);
    *offset = bloc;
}

/* Source: CoDUOMP.exe 0x00441600..0x00441620.
 * Evidence: repaired executable-gap record.
 * Name inferred from the canonical Huffman API and proved by its offset
 * copy-in/copy-out wrapper around the get_bit operation. */
int32_t Huff_getBit(const uint8_t *input, int32_t *offset)
{
    int32_t bit;
    bloc = *offset;
    bit = get_bit(input);
    *offset = bloc;
    return bit;
}

/* Source: CoDUOMP.exe 0x00441630..0x00441660.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol add_bit. */
static void add_bit(int8_t bit, uint8_t *output)
{
    if ((bloc & HUFFMAN_BYTE_BIT_MASK) == 0)
        output[bloc >> HUFFMAN_BYTE_OFFSET_SHIFT] = 0;
    output[bloc >> HUFFMAN_BYTE_OFFSET_SHIFT] |=
        (uint8_t)(bit << (bloc & HUFFMAN_BYTE_BIT_MASK));
    ++bloc;
}

/* Source: CoDUOMP.exe 0x00441670..0x00441692.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol get_bit. */
static int32_t get_bit(const uint8_t *input)
{
    const int32_t bit =
        (input[bloc >> HUFFMAN_BYTE_OFFSET_SHIFT] >>
         (bloc & HUFFMAN_BYTE_BIT_MASK)) & 1;
    ++bloc;
    return bit;
}

/* Source: CoDUOMP.exe 0x004416a0..0x004416c1.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol get_ppnode. */
static node_t **get_ppnode(huff_t *state)
{
    node_t **head;

    if (state->freelist == NULL)
        return &state->nodePtrs[state->blocPtrs++];

    head = state->freelist;
    state->freelist = (node_t **)*head;
    return head;
}

/* Source: CoDUOMP.exe 0x004416d0..0x004416de.
 * Evidence: repaired executable-gap record.
 * Name: exact same-module Mac symbol free_ppnode. */
static void free_ppnode(huff_t *state, node_t **head)
{
    *head = (node_t *)state->freelist;
    state->freelist = head;
}

/* Source: CoDUOMP.exe 0x004416e0..0x00441724.
 * Static helper role is proved by increment: exchange two tree nodes
 * without changing their linked-list positions. */
static void swap(huff_t *state, node_t *first,
                 node_t *second)
{
    node_t *firstParent = first->parent;
    node_t *secondParent = second->parent;

    if (firstParent != NULL) {
        if (firstParent->left == first)
            firstParent->left = second;
        else
            firstParent->right = second;
    } else {
        state->tree = second;
    }

    if (secondParent != NULL) {
        if (secondParent->left == second)
            secondParent->left = first;
        else
            secondParent->right = first;
    } else {
        state->tree = first;
    }

    first->parent = secondParent;
    second->parent = firstParent;
}

/* Source: CoDUOMP.exe 0x00441730..0x00441782.
 * Static helper role is proved by increment: exchange two nodes in the
 * adaptive tree's weight-ordered doubly linked list. */
static void swaplist(node_t *first, node_t *second)
{
    node_t *temporary;

    temporary = first->next;
    first->next = second->next;
    second->next = temporary;

    temporary = first->prev;
    first->prev = second->prev;
    second->prev = temporary;

    if (first->next == first)
        first->next = second;
    if (second->next == second)
        second->next = first;

    if (first->next != NULL)
        first->next->prev = first;
    if (second->next != NULL)
        second->next->prev = second;
    if (first->prev != NULL)
        first->prev->next = first;
    if (second->prev != NULL)
        second->prev->next = second;
}

/* Source: CoDUOMP.exe 0x00441790..0x0044186d.
 * Static helper role and recursion are proved by Huff_addRef and the direct
 * self-call at 0x00441846. The pointer-slot free list deliberately stores its
 * next link through a node-pointer slot, matching the original weak typing. */
static void increment(huff_t *state, node_t *node)
{
    node_t *leader;

    if (node == NULL)
        return;

    if (node->next != NULL && node->next->weight == node->weight) {
        leader = *node->head;
        if (leader != node->parent)
            swap(state, leader, node);
        swaplist(leader, node);
    }

    if (node->prev != NULL && node->prev->weight == node->weight) {
        *node->head = node->prev;
    } else {
        *node->head = NULL;
        free_ppnode(state, node->head);
    }

    ++node->weight;

    if (node->next != NULL && node->next->weight == node->weight) {
        node->head = node->next->head;
    } else {
        node->head = get_ppnode(state);
        *node->head = node;
    }

    if (node->parent != NULL) {
        increment(state, node->parent);
        if (node->prev == node->parent) {
            swaplist(node, node->parent);
            if (*node->head == node)
                *node->head = node->parent;
        }
    }
}

/* Source: CoDUOMP.exe 0x00441870..0x00441a02.
 * Name and byte-symbol argument: exact same-module Mac symbol Huff_addRef.
 * Every node/list mutation below maps to the PE offsets in node_t and
 * huff_t; the seemingly asymmetric head-slot assignments are
 * retained exactly. */
void Huff_addRef(huff_t *huff, uint8_t ch)
{
    node_t *tnode, *tnode2;

    if (huff->loc[ch] == NULL) { /* first transmission of this node */
        tnode = &huff->nodeList[huff->blocNode++];
        tnode2 = &huff->nodeList[huff->blocNode++];

        tnode2->symbol = INTERNAL_NODE;
        tnode2->weight = 1;
        tnode2->next = huff->lhead->next;
        if (huff->lhead->next) {
            huff->lhead->next->prev = tnode2;
            if (huff->lhead->next->weight == 1) {
                tnode2->head = huff->lhead->next->head;
            } else {
                tnode2->head = get_ppnode(huff);
                *tnode2->head = tnode2;
            }
        } else {
            tnode2->head = get_ppnode(huff);
            *tnode2->head = tnode2;
        }
        huff->lhead->next = tnode2;
        tnode2->prev = huff->lhead;

        tnode->symbol = ch;
        tnode->weight = 1;
        tnode->next = huff->lhead->next;
        if (huff->lhead->next) {
            huff->lhead->next->prev = tnode;
            if (huff->lhead->next->weight == 1) {
                tnode->head = huff->lhead->next->head;
            } else {
                /* this should never happen */
                tnode->head = get_ppnode(huff);
                *tnode->head = tnode2;
            }
        } else {
            /* this should never happen */
            tnode->head = get_ppnode(huff);
            *tnode->head = tnode;
        }
        huff->lhead->next = tnode;
        tnode->prev = huff->lhead;
        tnode->left = tnode->right = NULL;

        if (huff->lhead->parent) {
            if (huff->lhead->parent->left == huff->lhead) /* lhead is the NYT */
                huff->lhead->parent->left = tnode2;
            else
                huff->lhead->parent->right = tnode2;
        } else {
            huff->tree = tnode2;
        }

        tnode2->right = tnode;
        tnode2->left = huff->lhead;

        tnode2->parent = huff->lhead->parent;
        huff->lhead->parent = tnode->parent = tnode2;

        huff->loc[ch] = tnode;

        increment(huff, tnode2->parent);
    } else {
        increment(huff, huff->loc[ch]);
    }
}

/* Source: CoDUOMP.exe 0x00441a10..0x00441a68.
 * Name and arguments: exact same-module Mac symbol Huff_Receive. A null path
 * returns zero without modifying the caller's output symbol. */
int32_t Huff_Receive(node_t *node, int32_t *symbol,
                     const uint8_t *input)
{
    while (node != NULL && node->symbol == INTERNAL_NODE) {
        node = get_bit(input) != 0 ? node->right : node->left;
    }
    if (!node) {
        return 0;
    }
    return (*symbol = node->symbol);
}

/* Source: CoDUOMP.exe 0x00441a70..0x00441ad2.
 * Name and arguments: exact same-module Mac symbol Huff_offsetReceive. If
 * traversal fails, the output symbol is cleared but the caller's offset is
 * deliberately not advanced. */
void Huff_offsetReceive(node_t *node, int32_t *symbol,
                        const uint8_t *input, int32_t *offset)
{
    bloc = *offset;
    while (node != NULL && node->symbol == INTERNAL_NODE) {
        node = get_bit(input) != 0 ? node->right : node->left;
    }
    if (node == NULL) {
        *symbol = 0;
        return;
    }

    *symbol = node->symbol;
    *offset = bloc;
}

/* Source: CoDUOMP.exe 0x00441ae0..0x00441b63.
 * Name: exact same-module Mac symbol huffman_send. Recursing to the root before
 * emitting the edge bit produces the symbol's root-to-leaf code. */
static void huffman_send(node_t *node, node_t *child,
                         uint8_t *output)
{
    if (node->parent != NULL)
        huffman_send(node->parent, node, output);
    if (child) {
        if (node->right == child)
            add_bit(1, output);
        else
            add_bit(0, output);
    }
}

/* Source: CoDUOMP.exe 0x00441b70..0x00441d0d.
 * Name and arguments: exact same-module Mac symbol Huff_transmit. Unknown
 * symbols transmit the NYT code followed by the literal byte, most-significant
 * bit first. */
void Huff_transmit(huff_t *state, int32_t symbol, uint8_t *output)
{
    node_t *node;
    if (state->loc[symbol] == NULL) {
        int32_t bit;
        Huff_transmit(state, NYT, output);
        for (bit = HUFFMAN_BITS_PER_BYTE - 1; bit >= 0; --bit)
            add_bit((int8_t)((symbol >> bit) & 1), output);
        return;
    }

    node = state->loc[symbol];
    if (node->parent != NULL)
        huffman_send(node->parent, node, output);
}

/* Source: CoDUOMP.exe 0x00441d10..0x00441d3c.
 * Evidence: repaired executable-gap record.
 * Name and arguments: exact same-module Mac symbol Huff_offsetTransmit. */
void Huff_offsetTransmit(huff_t *state, int32_t symbol,
                         uint8_t *output, int32_t *offset)
{
    node_t *node;

    bloc = *offset;
    node = state->loc[symbol];
    if (node->parent != NULL)
        huffman_send(node->parent, node, output);
    *offset = bloc;
}

/* Source: CoDUOMP.exe 0x00441d40..0x00441f9c.
 * Name and arguments: exact same-module Mac symbol Huff_Decompress; the
 * Quake 3 body (seq 0x10000 at esp+0x7038, inline literal loop). */
void Huff_Decompress(msg_t *mbuf, int32_t offset)
{
    int32_t ch, cch, i, j, size;
    uint8_t seq[HUFFMAN_MESSAGE_SCRATCH_SIZE];
    uint8_t *buffer;
    huff_t huff;

    size = mbuf->cursize - offset;
    buffer = mbuf->data + offset;

    if (size <= 0)
        return;

    Com_Memset(&huff, 0, sizeof(huff_t));
    /* Initialize the tree and list with the NYT node. */
    huff.tree = huff.lhead = huff.ltail = huff.loc[NYT] = &huff.nodeList[huff.blocNode++];
    huff.tree->symbol = NYT;
    huff.tree->weight = 0;
    huff.lhead->next = huff.lhead->prev = NULL;
    huff.tree->parent = huff.tree->left = huff.tree->right = NULL;

    cch = buffer[0] * 256 + buffer[1];
    /* Do not overflow with bad messages. */
    if (cch > mbuf->maxsize - offset)
        cch = mbuf->maxsize - offset;
    bloc = HUFFMAN_INITIAL_BIT_OFFSET;

    for (j = 0; j < cch; j++) {
        ch = 0;
        /* Do not overflow reading from the message. */
        if ((bloc >> HUFFMAN_BYTE_OFFSET_SHIFT) > size) {
            seq[j] = 0;
            break;
        }
        Huff_Receive(huff.tree, &ch, buffer); /* get a character */
        if (ch == NYT) {
            /* NYT: read the literal symbol that follows. */
            ch = 0;
            for (i = 0; i < HUFFMAN_BITS_PER_BYTE; i++)
                ch = (ch << 1) + get_bit(buffer);
        }

        seq[j] = ch; /* write symbol */

        Huff_addRef(&huff, (uint8_t)ch); /* increment node */
    }
    mbuf->cursize = cch + offset;
    Com_Memcpy(mbuf->data + offset, seq, cch);
}

/* Source: CoDUOMP.exe 0x00441fa0..0x004420ea.
 * Name and arguments: exact same-module Mac symbol Huff_Compress. */
void Huff_Compress(msg_t *mbuf, int32_t offset)
{
    int32_t i, ch, size;
    uint8_t seq[HUFFMAN_MESSAGE_SCRATCH_SIZE];
    uint8_t *buffer;
    huff_t huff;

    size = mbuf->cursize - offset;
    buffer = mbuf->data + offset;

    if (size <= 0)
        return;

    Com_Memset(&huff, 0, sizeof(huff_t));
    /* Add the NYT (not yet transmitted) node into the tree/list. */
    huff.tree = huff.lhead = huff.loc[NYT] = &huff.nodeList[huff.blocNode++];
    huff.tree->symbol = NYT;
    huff.tree->weight = 0;
    huff.lhead->next = huff.lhead->prev = NULL;
    huff.tree->parent = huff.tree->left = huff.tree->right = NULL;
    huff.loc[NYT] = huff.tree;

    seq[0] = (size >> 8);
    seq[1] = size & 0xff;

    bloc = HUFFMAN_INITIAL_BIT_OFFSET;

    for (i = 0; i < size; i++) {
        ch = buffer[i];
        Huff_transmit(&huff, ch, seq); /* transmit symbol */
        Huff_addRef(&huff, (uint8_t)ch); /* do update */
    }

    bloc += HUFFMAN_BITS_PER_BYTE; /* next byte */

    mbuf->cursize = (bloc >> HUFFMAN_BYTE_OFFSET_SHIFT) + offset;
    Com_Memcpy(mbuf->data + offset, seq, (bloc >> HUFFMAN_BYTE_OFFSET_SHIFT));
}

/* Source: CoDUOMP.exe 0x004420f0..0x004421c7.
 * Name and aggregate argument: exact same-module Mac symbol Huff_Init. The
 * asymmetric initial tails are original: the decompressor initializes ltail,
 * while the zeroed compressor leaves ltail null. */
void Huff_Init(huffman_t *huff)
{
    Com_Memset(&huff->compressor, 0, sizeof(huff_t));
    Com_Memset(&huff->decompressor, 0, sizeof(huff_t));

    /* Initialize the tree and list with the NYT node. */
    huff->decompressor.tree = huff->decompressor.lhead = huff->decompressor.ltail = huff->decompressor.loc[NYT] =
        &huff->decompressor.nodeList[huff->decompressor.blocNode++];
    huff->decompressor.tree->symbol = NYT;
    huff->decompressor.tree->weight = 0;
    huff->decompressor.lhead->next = huff->decompressor.lhead->prev = NULL;
    huff->decompressor.tree->parent = huff->decompressor.tree->left = huff->decompressor.tree->right = NULL;

    /* Add the NYT (not yet transmitted) node into the tree/list. */
    huff->compressor.tree = huff->compressor.lhead = huff->compressor.loc[NYT] =
        &huff->compressor.nodeList[huff->compressor.blocNode++];
    huff->compressor.tree->symbol = NYT;
    huff->compressor.tree->weight = 0;
    huff->compressor.lhead->next = huff->compressor.lhead->prev = NULL;
    huff->compressor.tree->parent = huff->compressor.tree->left = huff->compressor.tree->right = NULL;
    huff->compressor.loc[NYT] = huff->compressor.tree;
}
