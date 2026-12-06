#pragma once

#include <cstdint>
#include "board.h"

// Limitele primite de la "go". -1 inseamna "nespecificat".
struct SearchLimits {
    int depth = 64;           // go depth N
    int64_t movetime = -1;    // go movetime <ms>: timp fix pe mutare
    int64_t wtime = -1;       // timpul ramas pe ceas, in ms
    int64_t btime = -1;
    int64_t winc = 0;         // incrementul pe mutare, in ms
    int64_t binc = 0;
    int movestogo = 0;        // cate mutari pana la urmatorul control de timp (0 = necunoscut)
};

// Cauta cea mai buna mutare: iterative deepening + alpha-beta + quiescence.
// Afiseaza pe parcurs linii UCI "info ...". Intoarce o mutare goala
// (from == NO_SQUARE) daca nu exista mutari legale.
Move search(Board& b, const SearchLimits& limits);
