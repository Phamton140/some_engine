import subprocess, sys

moves = [
    "e2e4","g8f6","e4e5","f6e4","d2d3","e4g5",
    "c1g5","f7f6","b1c3","f6e5","d3d4","e5d4",
    "d1d4","h8g8","g5e3","g7g5","g1f3","f8g7",
    "d4c4","g8f8","c3b5","c7c5","c4d3","g7b2"
]

for i in range(len(moves)):
    seq = " ".join(moves[:i+1])
    cmd = f"isready\nposition startpos moves {seq}\nd\nquit\n"
    result = subprocess.run(
        [r".\SOME.exe"],
        input=cmd, capture_output=True, text=True, timeout=5
    )
    output = result.stdout + result.stderr
    fen_line = ""
    for line in output.splitlines():
        if line.startswith("FEN:"):
            fen_line = line
    side = "W" if i % 2 == 1 else "B"  # after move i (0-indexed), side that just moved
    stm  = "B" if i % 2 == 0 else "W"  # next to move (opposite)
    # Check if parse failed
    failed = "[UCI ERR]" in output
    print(f"Move {i+1:2d} ({side}->{stm}): {moves[i]:6s}  {'PARSE FAIL!' if failed else fen_line}")
    if failed:
        print(f"  >> BOARD CORRUPTED after move {i+1}")
        break
