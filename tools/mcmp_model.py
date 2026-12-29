#!/usr/bin/env python3
"""The MCMP language model for the Android app (android/.../pack/Mcmp.kt).

MCMP is the text compression of MeshCore Open Advanced (MIT, github.com/HDDen/meshcore-open, docs/MCMP_V3_PROTOCOL.md);
the model is a part of the format, so its numbers are taken as they are from assets/models/model-en-ru.json and only
packed: big-endian, contexts of each order sorted by symbol numbers, for a binary search without building maps.

  tools/mcmp_model.py model-en-ru.json     writes android/app/src/main/assets/mcmp.bin
"""
import hashlib
import json
import struct
import sys
from pathlib import Path

SOURCE = 'https://raw.githubusercontent.com/HDDen/meshcore-open/f7e7c7d/assets/models/model-en-ru.json'
SHA256 = '0c296d5208b4c4016fb2e4ea6d4cdfd01dfe0cefd2d8069d0eecdc8adfb3c96c'
TARGET = Path(__file__).resolve().parent.parent / 'android/app/src/main/assets/mcmp.bin'


def varint(n):
    out = bytearray()
    while n > 127:
        out.append(n & 127 | 128)
        n >>= 7
    out.append(n)
    return out


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__ + '\nThe model: ' + SOURCE)
    raw = Path(sys.argv[1]).read_bytes()
    digest = hashlib.sha256(raw).hexdigest()
    if digest != SHA256:
        sys.exit(f'another model: sha256 {digest}, expected {SHA256}')
    model = json.loads(raw)
    order, tables = model['o'], model['c']
    # The order of the symbols is a part of the format: by UTF-16 code units.
    vocabulary = sorted(set(model['v']) | {'\x03', '\x04'}, key=lambda s: s.encode('utf-16-be'))
    number = {s: i for i, s in enumerate(vocabulary)}
    out = bytearray(b'MCMP1' + struct.pack('>BH', order, len(vocabulary)))
    for s in vocabulary:
        out += struct.pack('>I', ord(s))
    for n in range(order + 1):
        rows = sorted(([number[c] for c in context], counts) for context, counts in tables[n].items() if sum(counts.values()) > 0)
        out += struct.pack('>II', len(rows), sum(len(c) for _, c in rows))
        for context, counts in rows:
            assert len(context) == n
            out += struct.pack(f'>{n}H', *context) + varint(len(counts))
            for s, count in sorted((number[s], count) for s, count in counts.items()):
                out += struct.pack('>H', s) + varint(count)
    TARGET.write_bytes(out)
    print(f'{TARGET.name}: {len(out)} bytes, {len(vocabulary)} symbols, order {order}')


if __name__ == '__main__':
    main()
