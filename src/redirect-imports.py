from pathlib import Path
from struct import unpack_from
import sys

source, target = map(Path, sys.argv[1:])
image = bytearray(source.read_bytes())
def u16(offset):
    return unpack_from('<H', image, offset)[0]
def u32(offset):
    return unpack_from('<I', image, offset)[0]

pe = u32(0x3c)
assert image[pe:pe + 4] == b'PE\0\0' and u16(pe + 4) == 0x14c
optional = pe + 24
assert u16(optional) == 0x10b
sections = optional + u16(pe + 20)
def resolve(rva):
    for section in range(sections, sections + 40 * u16(pe + 6), 40):
        size, address, raw_size, raw = unpack_from('<IIII', image, section + 8)
        if address <= rva < address + min(size, raw_size):
            return raw + rva - address
    raise ValueError(f'Invalid RVA {rva:#x}')

imports = resolve(u32(optional + 104))
replacements = {b'winmm.dll': b'mrmmx.dll', b'advapi32.dll': b'mrreg032.dll'}
for offset in range(imports, imports + u32(optional + 108), 20):
    name_rva = u32(offset + 12)
    if not name_rva:
        break
    name = resolve(name_rva)
    end = image.index(0, name)
    original = bytes(image[name:end]).lower()
    if original in replacements:
        replacement = replacements.pop(original)
        assert end - name == len(replacement)
        image[name:end] = replacement
assert not replacements, replacements
target.write_bytes(image)
