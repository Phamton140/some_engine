"""
Verifica si hay colisiones en el magic bishop para g7 (square 54).
"""
import struct

# Square 54 = G7, rank=6, file=6
# Bishop mask for g7: F6,E5,D4,C3,B2 (going down-left)
# i>0 && j>0 condition in the code

def makeSquare(f, r):
    return r * 8 + f

def bb(sq):
    return 1 << sq

def bishopMask(s):
    mask = 0
    r, f = s >> 3, s & 7
    i, j = r+1, f+1
    while i < 7 and j < 7:
        mask |= bb(makeSquare(j, i)); i+=1; j+=1
    i, j = r+1, f-1
    while i < 7 and j > 0:
        mask |= bb(makeSquare(j, i)); i+=1; j-=1
    i, j = r-1, f+1
    while i > 0 and j < 7:
        mask |= bb(makeSquare(j, i)); i-=1; j+=1
    i, j = r-1, f-1
    while i > 0 and j > 0:
        mask |= bb(makeSquare(j, i)); i-=1; j-=1
    return mask

def bishopAttacksForOcc(s, occ):
    atk = 0
    r, f = s >> 3, s & 7
    for i, j in [(r+1,f+1),(r+1,f-1),(r-1,f+1),(r-1,f-1)]:
        di, dj = (1 if i > r else -1), (1 if j > f else -1)
        ci, cj = i, j
        while 0 <= ci < 8 and 0 <= cj < 8:
            sq = makeSquare(cj, ci)
            atk |= bb(sq)
            if occ & bb(sq):
                break
            ci += di; cj += dj
    return atk

# G7 = square 54
s = 54
magic = 0x2048060805012421  # index 63 in BISHOP_MAGICS (last entry)
# Wait, let me recalculate: BISHOP_MAGICS[54]
# Lines 50-65 in code: 4 per line
# Line 50: [0,1,2,3], line 51: [4,5,6,7], ...
# Line 63: [48,49,50,51], line 64: [52,53,54,55], line 65: [56,57,58,59], line 66: [60,61,62,63]
# Actually let me count the actual values from the source:
bishop_magics = [
    0x40040844404084,   0x2004208a004208,  0x10190041080202,   0x108060845042010,
    0x581104180800210,  0x2112080446200010,0x1080820820060210, 0x3c0808410220200,
    0x4050404440404,    0x21001420088,      0x24d0080801082102, 0x1020a0a020400,
    0x40308200402,      0x4011002100800,    0x401484104104005,  0x801010402020200,
    0x400210c3880100,   0x404022024108200,  0x810018200204102,  0x4002801a02003,
    0x85040820080400,   0x810102c808880400, 0xe900410884800,    0x8002020480840102,
    0x220200865090201,  0x2010100a02021202, 0x152048408022401,  0x20080002170201,
    0x264038060100,     0x2008001000808026, 0x1250200040202,    0x9004141002004000,
    0x3002008806000040, 0x2010080083044,    0x4011111100408200, 0x8000808081800,
    0x460806204810,     0x1a40a0400420040,  0x4000810850400082, 0x40600010801024,
    0x1802004808200100, 0x1000211020040202, 0x1400008810080402, 0x40040200800804,
    0x20200308220200,   0x400208882020100,  0x4011008010804040, 0x2440102120014080,
    0x91009014603800,   0x4060804800400,    0x40100041208200,   0x20104010004002,
    0x200410012002,     0x402004002003,      0x20002003004808,   0x1200082020202,
    0x410002011080800,  0x80910808020c00,   0x8020088008240400, 0x448040008041100,
    0x100820804048044,  0x308410040040842,  0x8048400008021808, 0x2048060805012421
]

magic = bishop_magics[s]
mask = bishopMask(s)
shift = 64 - bin(mask).count('1')

print(f"Square G7 = {s}")
print(f"Mask = {bin(mask)}")
print(f"Mask bits = {bin(mask).count('1')}")
print(f"Magic = {hex(magic)}")
print(f"Shift = {shift}")

# Check which squares are in the mask
print("Mask squares:")
for sq in range(64):
    if mask & bb(sq):
        f, r = sq & 7, sq >> 3
        print(f"  sq={sq} ({chr(ord('a')+f)}{r+1})")

# Generate all subsets and check for collisions
table = {}
collisions = 0
n = bin(mask).count('1')
for sub_idx in range(1 << n):
    # Generate subset via carry-rippler
    pass

# Use carry-rippler enumeration
occ = 0
subsets = []
while True:
    subsets.append(occ)
    occ = (occ - mask) & mask
    if occ == 0:
        break

print(f"\nTotal subsets: {len(subsets)}")

for occ in subsets:
    idx = ((occ * magic) & 0xFFFFFFFFFFFFFFFF) >> shift
    expected = bishopAttacksForOcc(s, occ)
    if idx in table:
        if table[idx] != expected:
            print(f"COLLISION at idx={idx}: occ={hex(occ)}, expected={hex(expected)}, stored={hex(table[idx])}")
            collisions += 1
    else:
        table[idx] = expected

print(f"Collisions: {collisions}")
print()

# Test the specific occupancy for our position (empty board)
occ_test = 0  # empty board
idx_test = ((occ_test * magic) & 0xFFFFFFFFFFFFFFFF) >> shift
atk_test = table.get(idx_test, None)
print(f"Empty board test: idx={idx_test}, attack={hex(atk_test) if atk_test else 'NOT IN TABLE'}")
real_atk = bishopAttacksForOcc(s, occ_test)
print(f"Real attack (empty board): {hex(real_atk)}")

# Check if b2 and c3 are in the attack
b2 = makeSquare(1, 1)  # b2
c3 = makeSquare(2, 2)  # c3
print(f"B2 (sq={b2}) in real attack: {bool(real_atk & bb(b2))}")
print(f"C3 (sq={c3}) in real attack: {bool(real_atk & bb(c3))}")
print(f"B2 in table attack: {bool(atk_test & bb(b2)) if atk_test else 'N/A'}")
