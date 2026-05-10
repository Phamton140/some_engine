import subprocess

moves = [
    "e2e4","g8f6","e4e5","f6e4","d2d3","e4g5",
    "c1g5","f7f6","b1c3","f6e5","d3d4","e5d4",
    "d1d4","h8g8","g5e3","g7g5","g1f3","f8g7",
    "d4c4","g8f8","c3b5","c7c5","c4d3","g7b2"
]

# Test each move by doing perft 1 on bishop moves from g7
# after move 23, to see which squares the bishop can reach
seq23 = " ".join(moves[:23])
cmd = f"isready\nposition startpos moves {seq23}\nperft 1\nquit\n"
result = subprocess.run([r".\SOME.exe"], input=cmd, capture_output=True, text=True, timeout=10)
print("=== PERFT 1 after 23 moves ===")
for line in result.stdout.splitlines():
    print(line)
print("STDERR:", result.stderr.strip())
print()

# Now let's check if it's a bitboard vs m_pieces discrepancy
# by checking perft 1 for specific moves
print("=== Checking if g7 bishop can reach diagonal squares ===")
diag_moves = ["g7b2","g7c3","g7d4","g7e5","g7f6"]
for mv in diag_moves:
    in_perft = mv in result.stdout
    print(f"  {mv}: {'YES' if in_perft else 'NOT FOUND'}")
