#include "perft.h"

#include <chrono>
#include <iostream>
#include "movegen.h"

uint64_t perft(Board& b, int depth) {
    if (depth == 0) return 1;

    MoveList list;
    generate_legal_moves(b, list);
    if (depth == 1) return list.count;

    uint64_t nodes = 0;
    for (int i = 0; i < list.count; i++) {
        b.make_move(list.moves[i]);
        nodes += perft(b, depth - 1);
        b.unmake_move();
    }
    return nodes;
}

void perft_divide(Board& b, int depth) {
    auto start = std::chrono::steady_clock::now();

    MoveList list;
    generate_legal_moves(b, list);
    uint64_t total = 0;
    for (int i = 0; i < list.count; i++) {
        b.make_move(list.moves[i]);
        uint64_t n = depth > 1 ? perft(b, depth - 1) : 1;
        b.unmake_move();
        std::cout << list.moves[i].to_uci() << ": " << n << "\n";
        total += n;
    }

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - start).count();
    std::cout << "\nNoduri: " << total << "  (" << ms << " ms)\n\n";
}

// Pozitii de test de pe https://www.chessprogramming.org/Perft_Results
struct PerftTest {
    const char* name;
    const char* fen;
    int depth;
    uint64_t expected;
};

static const PerftTest TESTS[] = {
    {"start",     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 1, 20},
    {"start",     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 3, 8902},
    {"start",     "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", 5, 4865609},
    {"kiwipete",  "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 1, 48},
    {"kiwipete",  "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1", 4, 4085603},
    {"pos3",      "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1", 5, 674624},
    {"pos4",      "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1", 4, 422333},
    {"pos5",      "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8", 4, 2103487},
    {"pos6",      "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10", 4, 3894594},
};

void perft_suite() {
    int passed = 0, total = 0;
    for (const PerftTest& t : TESTS) {
        Board b;
        b.set_fen(t.fen);
        auto start = std::chrono::steady_clock::now();
        uint64_t got = perft(b, t.depth);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      std::chrono::steady_clock::now() - start).count();

        bool ok = got == t.expected;
        passed += ok;
        total++;
        std::cout << (ok ? "[OK]   " : "[FAIL] ") << t.name << " adancime " << t.depth
                  << ": " << got << " (asteptat " << t.expected << ")  " << ms << " ms\n";
    }
    std::cout << "\n" << passed << "/" << total << " teste trecute\n\n";
}
