# nice
Novice Implemented Chess Engine

`nice` is a small C++ chess-engine starter. It currently supports:

- FEN loading
- legal move generation
- basic castling, promotion, and en passant handling
- simple material evaluation
- alpha-beta negamax search
- a minimal UCI-style command loop
- a native Windows GUI

Build:

```sh
make
```

Launch the GUI:

```sh
.\nice-gui.exe
```

Try it:

```text
uci
isready
d
moves
go depth 3
quit
```

Roadmap:

1. Add perft tests for move-generation correctness.
2. Add Zobrist hashing and a transposition table.
3. Improve move ordering with captures, killer moves, and history heuristics.
4. Add quiescence search so the engine avoids obvious tactical horizon issues.
5. Improve evaluation with piece-square tables, king safety, pawn structure, and mobility.
6. Add iterative deepening, time management, and richer UCI options.
7. Split the single-file prototype into modules once the behavior is stable.
