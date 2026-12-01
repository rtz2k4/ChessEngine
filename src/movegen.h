#pragma once

#include "board.h"

// Genereaza toate mutarile "pseudo-legale": respecta cum se misca piesele,
// dar pot lasa propriul rege in sah. TODO: de implementat de tine.
void generate_pseudo_legal_moves(const Board& b, MoveList& list);

// Filtreaza mutarile pseudo-legale: le joaca pe rand si le pastreaza doar pe
// cele dupa care propriul rege NU e in sah.
void generate_legal_moves(Board& b, MoveList& list);
