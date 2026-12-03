# ChessEngine

A chess engine written in C++, built step by step.

## Status

- [x] Board representation (mailbox, 64 squares)
- [x] FEN parsing and printing
- [x] Square attack detection
- [x] Make / unmake move
- [x] Move generation (verified with perft)
- [ ] UCI protocol
- [ ] Search (alpha-beta, iterative deepening, quiescence)
- [ ] Evaluation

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
| `uci`, `isready`, `go` | Basic UCI commands |
| `quit` | Exit |
