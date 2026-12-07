#!/usr/bin/env python3
# Builds russian.gxt from russian.txt.
# gxt.exe only knows the mobile russian letters, the PC font in fonts_r.txd has its own.

import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SOURCE = os.path.join(HERE, 'russian.txt')
OUTPUT = os.path.join(HERE, '..', '..', 'gamefiles', 'TEXT', 'russian.gxt')

MAIN_TABLE = 'MAIN'
NAME_SIZE = 8
ENTRY_SIZE = 12

# letters that look like latin ones use the latin glyph
SHARED = dict(zip('АЕКОРСТХаекорсх', 'AEKOPCTXaekopcx'))
SHARED['т'] = 'y'
SHARED['Ё'] = 'E'
SHARED['ё'] = 'e'

FIRST_UPPER = 0x80
UPPER = 'БВГДЖЗИЙЛМНПУФЦЧШЩЫЬЭЮ'
FIRST_LOWER = 0x97
LOWER = 'бвгджзийлмнпуфцчшщыьэюЯяъ'

LETTERS = {letter: ord(latin) for letter, latin in SHARED.items()}
LETTERS.update({letter: FIRST_UPPER + i for i, letter in enumerate(UPPER)})
LETTERS.update({letter: FIRST_LOWER + i for i, letter in enumerate(LOWER)})
# the font has no capital hard sign
LETTERS['Ъ'] = LETTERS['ъ']

KEY_LINE = re.compile(r'^\[(?P<key>[^:\]]+)(?::(?P<table>[^\]]+))?\]$')
NAME = re.compile(r'^[A-Z0-9_]+$')
COMMENT = re.compile(r'\{.*?\}', re.DOTALL)


def fail(message):
    sys.exit('russian.py: ' + message)


def encode_text(key, text):
    codes = []
    for letter in text:
        code = LETTERS.get(letter, ord(letter))
        if code >= FIRST_UPPER and letter not in LETTERS:
            fail('%s has "%s", which the russian font can not show' % (key, letter))
        codes.append(code)
    codes.append(0)
    return struct.pack('<%dH' % len(codes), *codes)


def check_name(name):
    if not NAME.match(name) or len(name) >= NAME_SIZE:
        fail('"%s" is not a name of up to %d capitals, digits and _' % (name, NAME_SIZE - 1))


def read_tables(path):
    with open(path, encoding='utf-8-sig') as source:
        lines = COMMENT.sub('', source.read()).split('\n')

    tables = {MAIN_TABLE: {}}
    texts = None
    for line in lines:
        # some texts end in a space that the game shows
        line = line.rstrip('\r')
        found = KEY_LINE.match(line.strip())
        if found:
            key, table = found.group('key'), found.group('table') or MAIN_TABLE
            check_name(key)
            check_name(table)
            texts = tables.setdefault(table, {})
            if key in texts:
                fail('%s is in table %s twice' % (key, table))
            texts[key] = ''
        elif line.strip() and texts is None:
            fail('"%s" comes before the first key' % line)
        elif line.strip() and texts[key]:
            fail('%s has a second line of text' % key)
        elif line.strip():
            texts[key] = line
    return tables


def pack_name(name):
    return name.encode('ascii').ljust(NAME_SIZE, b'\0')


def build_table(name, texts):
    keys = b''
    data = b''
    for key in sorted(texts):
        keys += struct.pack('<I', len(data)) + pack_name(key)
        data += encode_text(key, texts[key])

    block = b'TKEY' + struct.pack('<I', len(keys)) + keys
    block += b'TDAT' + struct.pack('<I', len(data)) + data
    if name != MAIN_TABLE:
        block = pack_name(name) + block
    return block


def build_gxt(tables):
    names = [MAIN_TABLE] + sorted(name for name in tables if name != MAIN_TABLE)
    offset = NAME_SIZE + len(names) * ENTRY_SIZE

    index = b''
    blocks = b''
    for name in names:
        index += pack_name(name) + struct.pack('<I', offset + len(blocks))
        blocks += build_table(name, tables[name])
    return b'TABL' + struct.pack('<I', len(index)) + index + blocks


def main():
    tables = read_tables(SOURCE)
    gxt = build_gxt(tables)
    with open(OUTPUT, 'wb') as output:
        output.write(gxt)

    print('Table %s has %d keys' % (MAIN_TABLE, len(tables[MAIN_TABLE])))
    print('%d mission tables' % (len(tables) - 1))


if __name__ == '__main__':
    main()
