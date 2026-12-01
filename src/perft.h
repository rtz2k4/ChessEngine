#pragma once

#include <cstdint>
#include "board.h"

// Numara toate pozitiile frunza pana la adancimea `depth`.
uint64_t perft(Board& b, int depth);

// La fel, dar afiseaza numarul pentru fiecare mutare de la radacina.
// Foarte util la depanare: compari cu Stockfish ("go perft N") si vezi
// exact pe ce mutare difera.
void perft_divide(Board& b, int depth);

// Ruleaza pozitiile standard de test, cu rezultatele cunoscute.
void perft_suite();
