#include "evaluate.h"

// ---------------------------------------------------------------------------
// Tabele piesa-patrat (piece-square tables): un bonus sau o penalizare pentru
// fiecare piesa in functie de patratul pe care sta. De ex. caii sunt mai buni
// in centru, pionii valoreaza mai mult cand sunt aproape de promovare.
//
// Tabelele sunt scrise "cum vezi tabla" din perspectiva albului: primul rand
// e linia 8, ultimul e linia 1. Valori din "Simplified Evaluation Function"
// (https://www.chessprogramming.org/Simplified_Evaluation_Function).
// ---------------------------------------------------------------------------

static const int PAWN_PST[64] = {
     0,   0,   0,   0,   0,   0,   0,   0,
    50,  50,  50,  50,  50,  50,  50,  50,
    10,  10,  20,  30,  30,  20,  10,  10,
     5,   5,  10,  25,  25,  10,   5,   5,
     0,   0,   0,  20,  20,   0,   0,   0,
     5,  -5, -10,   0,   0, -10,  -5,   5,
     5,  10,  10, -20, -20,  10,  10,   5,
     0,   0,   0,   0,   0,   0,   0,   0,
};

static const int KNIGHT_PST[64] = {
   -50, -40, -30, -30, -30, -30, -40, -50,
   -40, -20,   0,   0,   0,   0, -20, -40,
   -30,   0,  10,  15,  15,  10,   0, -30,
   -30,   5,  15,  20,  20,  15,   5, -30,
   -30,   0,  15,  20,  20,  15,   0, -30,
   -30,   5,  10,  15,  15,  10,   5, -30,
   -40, -20,   0,   5,   5,   0, -20, -40,
   -50, -40, -30, -30, -30, -30, -40, -50,
};

static const int BISHOP_PST[64] = {
   -20, -10, -10, -10, -10, -10, -10, -20,
   -10,   0,   0,   0,   0,   0,   0, -10,
   -10,   0,   5,  10,  10,   5,   0, -10,
   -10,   5,   5,  10,  10,   5,   5, -10,
   -10,   0,  10,  10,  10,  10,   0, -10,
   -10,  10,  10,  10,  10,  10,  10, -10,
   -10,   5,   0,   0,   0,   0,   5, -10,
   -20, -10, -10, -10, -10, -10, -10, -20,
};

static const int ROOK_PST[64] = {
     0,   0,   0,   0,   0,   0,   0,   0,
     5,  10,  10,  10,  10,  10,  10,   5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
    -5,   0,   0,   0,   0,   0,   0,  -5,
     0,   0,   0,   5,   5,   0,   0,   0,
};

static const int QUEEN_PST[64] = {
   -20, -10, -10,  -5,  -5, -10, -10, -20,
   -10,   0,   0,   0,   0,   0,   0, -10,
   -10,   0,   5,   5,   5,   5,   0, -10,
    -5,   0,   5,   5,   5,   5,   0,  -5,
     0,   0,   5,   5,   5,   5,   0,  -5,
   -10,   5,   5,   5,   5,   5,   0, -10,
   -10,   0,   5,   0,   0,   0,   0, -10,
   -20, -10, -10,  -5,  -5, -10, -10, -20,
};

// Regele are doua tabele: in mijlocul jocului sta ascuns dupa pioni,
// in final trebuie sa vina in centru si sa participe.
static const int KING_MG_PST[64] = {
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -30, -40, -40, -50, -50, -40, -40, -30,
   -20, -30, -30, -40, -40, -30, -30, -20,
   -10, -20, -20, -20, -20, -20, -20, -10,
    20,  20,   0,   0,   0,   0,  20,  20,
    20,  30,  10,   0,   0,  10,  30,  20,
};

static const int KING_EG_PST[64] = {
   -50, -40, -30, -20, -20, -30, -40, -50,
   -30, -20, -10,   0,   0, -10, -20, -30,
   -30, -10,  20,  30,  30,  20, -10, -30,
   -30, -10,  30,  40,  40,  30, -10, -30,
   -30, -10,  30,  40,  40,  30, -10, -30,
   -30, -10,  20,  30,  30,  20, -10, -30,
   -30, -30,   0,   0,   0,   0, -30, -30,
   -50, -30, -30, -30, -30, -30, -30, -50,
};

static const int* const PST[5] = {PAWN_PST, KNIGHT_PST, BISHOP_PST, ROOK_PST, QUEEN_PST};

// Materialul "greu" (fara pioni si regi) din pozitia de start, pentru ambele
// culori: 2 * (2 cai + 2 nebuni + 2 turi + dama).
static const int START_PIECE_MATERIAL = 2 * (2 * 320 + 2 * 330 + 2 * 500 + 900);

// Indexul in tabel. Tabelul incepe cu linia 8, iar la noi a1 = 0, deci pentru
// alb intoarcem tabla pe verticala (s ^ 56 schimba linia r in 7 - r).
// Pentru negru tabla e deja "intoarsa", asa ca folosim patratul direct.
static int pst_index(Square s, Color c) {
    return c == WHITE ? (s ^ 56) : s;
}

int evaluate(const Board& b) {
    int score[2] = {0, 0};
    int piece_material = 0;
    Square king_sq[2] = {NO_SQUARE, NO_SQUARE};

    for (Square s = 0; s < 64; s++) {
        Piece p = b.squares[s];
        if (p == EMPTY) continue;
        Color c = color_of(p);
        PieceType t = type_of(p);

        if (t == KING) {
            king_sq[c] = s;
            continue;
        }
        score[c] += PIECE_VALUE[t] + PST[t][pst_index(s, c)];
        if (t != PAWN) piece_material += PIECE_VALUE[t];
    }

    // Faza jocului: 256 = mijlocul jocului (toate piesele pe tabla),
    // 0 = final (au ramas doar regi si pioni). Amestecam cele doua tabele
    // ale regelui proportional, ca sa nu avem un "salt" brusc al evaluarii.
    int phase = piece_material * 256 / START_PIECE_MATERIAL;
    if (phase > 256) phase = 256;

    for (int c = WHITE; c <= BLACK; c++) {
        if (king_sq[c] == NO_SQUARE) continue;
        int i = pst_index(king_sq[c], Color(c));
        score[c] += (KING_MG_PST[i] * phase + KING_EG_PST[i] * (256 - phase)) / 256;
    }

    int white_view = score[WHITE] - score[BLACK];
    return b.side == WHITE ? white_view : -white_view;
}
