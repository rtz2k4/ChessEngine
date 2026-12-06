#pragma once

#include "board.h"

// Valoarea pieselor in centipioni (100 = un pion). Regele nu are valoare:
// nu poate fi capturat, iar pierderea lui (matul) e tratata separat in cautare.
const int PIECE_VALUE[6] = {100, 320, 330, 500, 900, 0};

// Evaluarea statica a pozitiei, in centipioni, din perspectiva celui la mutare:
// pozitiv = bine pentru cel care muta. Asa cere negamax-ul.
int evaluate(const Board& b);
