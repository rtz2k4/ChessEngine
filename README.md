# ChessEngine

A chess engine written in C++, built step by step.

## Status

- [x] Board representation (mailbox, 64 squares)
- [x] FEN parsing and printing
- [x] Square attack detection
- [x] Make / unmake move
- [x] Move generation (verified with perft)
- [x] UCI protocol
- [x] Search (alpha-beta, iterative deepening, quiescence)
- [x] Evaluation (material + piece-square tables)

## Build

Requires g++ with C++14 support.

Windows:

```
build.bat
```

Linux:

```
./build.sh
```

## Usage

Run `chess.exe` (Windows) or `./chess` (Linux) and type commands:

| Command | Description |
|---|---|
| `d` | Print the board |
| `position startpos` / `position fen <fen>` | Set up a position |
| `moves` | List legal moves |
| `perft <depth>` | Count leaf nodes, per root move |
| `perftsuite` | Run the standard perft test positions |
| `eval` | Static evaluation for the side to move |
| `go depth N` / `go movetime <ms>` / `go wtime .. btime ..` | Search and print the best move |
| `uci`, `isready`, `ucinewgame` | UCI handshake |
| `quit` | Exit |

## Testing strength

`tools/compare.sh` measures whether a change makes the engine stronger. It builds
the current `src/` and an older commit, then plays them against each other with
[fastchess](https://github.com/Disservin/fastchess), starting from the openings in
`tools/openings.txt` (each played with both colors). The match uses SPRT and stops
by itself once the result is statistically clear.

Install fastchess once (next to this project):

```
cd ..
git clone https://github.com/Disservin/fastchess.git
cd fastchess && make -j4
```

Run a match:

```
tools/compare.sh            # current code vs the last commit
tools/compare.sh 054977b    # current code vs a specific commit
TC=5+0.05 tools/compare.sh  # faster games
```

Results: `H1 accepted` means the change gains Elo; `H0 accepted` means it does not.
Games are saved as PGN in `tools/out/`.
