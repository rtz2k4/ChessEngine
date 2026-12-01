#pragma once

#include <cstdint>
#include <string>

// ---------------------------------------------------------------------------
// Tipuri de baza folosite peste tot in engine.
// ---------------------------------------------------------------------------

enum Color { WHITE, BLACK, NO_COLOR };

inline Color opposite(Color c) { return c == WHITE ? BLACK : WHITE; }

enum PieceType { PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING, NO_PIECE_TYPE };

// Piesele colorate: primele 6 sunt albe, urmatoarele 6 negre.
enum Piece { WP, WN, WB, WR, WQ, WK, BP, BN, BB, BR, BQ, BK, EMPTY };

inline Piece make_piece(Color c, PieceType t) { return Piece(c * 6 + t); }
inline Color color_of(Piece p) { return p == EMPTY ? NO_COLOR : (p < BP ? WHITE : BLACK); }
inline PieceType type_of(Piece p) { return p == EMPTY ? NO_PIECE_TYPE : PieceType(p % 6); }

// Patratele: a1 = 0, b1 = 1, ..., h1 = 7, a2 = 8, ..., h8 = 63.
typedef int Square;
const Square NO_SQUARE = -1;

inline int file_of(Square s) { return s & 7; }   // coloana 0..7 (a..h)
inline int rank_of(Square s) { return s >> 3; }  // linia 0..7 (1..8)
inline Square make_square(int file, int rank) { return rank * 8 + file; }

std::string square_to_string(Square s);           // 0 -> "a1"
Square string_to_square(const std::string& str);  // "e4" -> 28, invalid -> NO_SQUARE

// Drepturi de rocada, stocate ca biti intr-un int.
enum CastlingRight {
    WHITE_OO  = 1,  // alb, rocada mica
    WHITE_OOO = 2,  // alb, rocada mare
    BLACK_OO  = 4,
    BLACK_OOO = 8
};

// ---------------------------------------------------------------------------
// Mutari
// ---------------------------------------------------------------------------

enum MoveFlag {
    FLAG_NONE        = 0,
    FLAG_CAPTURE     = 1,
    FLAG_DOUBLE_PUSH = 2,  // pion avanseaza doua patrate (creeaza en passant)
    FLAG_EN_PASSANT  = 4,
    FLAG_CASTLE      = 8
};

struct Move {
    Square from = NO_SQUARE;
    Square to = NO_SQUARE;
    PieceType promotion = NO_PIECE_TYPE;  // KNIGHT/BISHOP/ROOK/QUEEN la promovare
    int flags = FLAG_NONE;

    Move() {}
    Move(Square f, Square t, int fl = FLAG_NONE, PieceType promo = NO_PIECE_TYPE)
        : from(f), to(t), promotion(promo), flags(fl) {}

    std::string to_uci() const;  // ex: "e2e4", "e7e8q"
};

// Lista de mutari de dimensiune fixa (mai rapida decat std::vector).
// 256 ajunge: maximul cunoscut intr-o pozitie legala e 218.
struct MoveList {
    Move moves[256];
    int count = 0;

    void add(const Move& m) { moves[count++] = m; }
    void clear() { count = 0; }
};
