#include "board.h"

#include <iostream>
#include <sstream>

static const char* PIECE_CHARS = "PNBRQKpnbrqk";

static Piece char_to_piece(char c) {
    for (int i = 0; i < 12; i++)
        if (PIECE_CHARS[i] == c) return Piece(i);
    return EMPTY;
}

static char piece_to_char(Piece p) {
    return p == EMPTY ? '.' : PIECE_CHARS[p];
}

Board::Board() {
    for (int i = 0; i < 64; i++) squares[i] = EMPTY;
}

// ---------------------------------------------------------------------------
// FEN
// ---------------------------------------------------------------------------

bool Board::set_fen(const std::string& fen) {
    Board b;  // parsam intr-o tabla temporara; daca FEN-ul e invalid, nu stricam nimic
    std::istringstream ss(fen);
    std::string placement, side_str, castle_str = "-", ep_str = "-";

    if (!(ss >> placement >> side_str)) return false;
    ss >> castle_str >> ep_str;
    int half = 0, full = 1;
    if (ss >> half) ss >> full;

    // 1. Pozitia pieselor, de la linia 8 spre linia 1
    int file = 0, rank = 7;
    for (char c : placement) {
        if (c == '/') {
            if (file != 8) return false;
            rank--;
            file = 0;
        } else if (c >= '1' && c <= '8') {
            file += c - '0';
        } else {
            Piece p = char_to_piece(c);
            if (p == EMPTY || file > 7 || rank < 0) return false;
            b.squares[make_square(file, rank)] = p;
            file++;
        }
        if (file > 8) return false;
    }
    if (rank != 0 || file != 8) return false;

    // 2. Cine muta
    if (side_str == "w") b.side = WHITE;
    else if (side_str == "b") b.side = BLACK;
    else return false;

    // 3. Rocade
    b.castling = 0;
    for (char c : castle_str) {
        switch (c) {
            case 'K': b.castling |= WHITE_OO; break;
            case 'Q': b.castling |= WHITE_OOO; break;
            case 'k': b.castling |= BLACK_OO; break;
            case 'q': b.castling |= BLACK_OOO; break;
            case '-': break;
            default: return false;
        }
    }

    // 4. En passant
    if (ep_str == "-") b.ep_square = NO_SQUARE;
    else {
        b.ep_square = string_to_square(ep_str);
        if (b.ep_square == NO_SQUARE) return false;
    }

    b.halfmove_clock = half;
    b.fullmove_number = full;

    *this = b;
    return true;
}

std::string Board::get_fen() const {
    std::string fen;
    for (int rank = 7; rank >= 0; rank--) {
        int empty = 0;
        for (int file = 0; file < 8; file++) {
            Piece p = squares[make_square(file, rank)];
            if (p == EMPTY) { empty++; continue; }
            if (empty) { fen += char('0' + empty); empty = 0; }
            fen += piece_to_char(p);
        }
        if (empty) fen += char('0' + empty);
        if (rank > 0) fen += '/';
    }

    fen += side == WHITE ? " w " : " b ";

    if (castling == 0) fen += '-';
    if (castling & WHITE_OO)  fen += 'K';
    if (castling & WHITE_OOO) fen += 'Q';
    if (castling & BLACK_OO)  fen += 'k';
    if (castling & BLACK_OOO) fen += 'q';

    fen += ' ' + square_to_string(ep_square);

    std::ostringstream tail;
    tail << ' ' << halfmove_clock << ' ' << fullmove_number;
    return fen + tail.str();
}

void Board::print() const {
    std::cout << "\n   +---+---+---+---+---+---+---+---+\n";
    for (int rank = 7; rank >= 0; rank--) {
        std::cout << ' ' << rank + 1 << " |";
        for (int file = 0; file < 8; file++)
            std::cout << ' ' << piece_to_char(squares[make_square(file, rank)]) << " |";
        std::cout << "\n   +---+---+---+---+---+---+---+---+\n";
    }
    std::cout << "     a   b   c   d   e   f   g   h\n\n";
    std::cout << "La mutare: " << (side == WHITE ? "alb" : "negru") << "\n";
    std::cout << "FEN: " << get_fen() << "\n\n";
}

Square Board::find_king(Color c) const {
    Piece king = make_piece(c, KING);
    for (int s = 0; s < 64; s++)
        if (squares[s] == king) return s;
    return NO_SQUARE;
}

bool Board::in_check(Color c) const {
    Square k = find_king(c);
    return k != NO_SQUARE && is_square_attacked(k, opposite(c));
}

// ---------------------------------------------------------------------------
// TODO (Etapa 1): functiile de mai jos sunt doar schelet.
// ---------------------------------------------------------------------------

static bool on_board(int file, int rank) {
    return file >= 0 && file <= 7 && rank >= 0 && rank <= 7;
}

// Directii ca perechi (pas pe coloana, pas pe linie)
static const int KNIGHT_DIRS[8][2]   = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
static const int KING_DIRS[8][2]     = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
static const int DIAGONAL_DIRS[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
static const int STRAIGHT_DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

// Ideea: in loc sa cautam toate piesele adversarului si sa vedem ce ataca,
// "privim inapoi" din patratul s: daca un cal de pe s ar putea sari pe un cal
// advers, atunci si calul acela poate sari pe s. Merge la fel pentru toate piesele
// (cu exceptia pionilor, care ataca doar inainte, deci directia se inverseaza).
bool Board::is_square_attacked(Square s, Color by) const {
    int f = file_of(s), r = rank_of(s);

    // 1. Pioni. Un pion alb ataca in sus, deci pionul alb care ataca s sta
    //    cu o linie MAI JOS (r - 1). Pentru negru e invers (r + 1).
    Piece pawn = make_piece(by, PAWN);
    int pawn_rank = (by == WHITE) ? r - 1 : r + 1;
    for (int df = -1; df <= 1; df += 2) {
        int pf = f + df;
        if (on_board(pf, pawn_rank) && squares[make_square(pf, pawn_rank)] == pawn)
            return true;
    }

    // 2. Cai: cele 8 sarituri
    Piece knight = make_piece(by, KNIGHT);
    for (const auto& d : KNIGHT_DIRS) {
        int nf = f + d[0], nr = r + d[1];
        if (on_board(nf, nr) && squares[make_square(nf, nr)] == knight)
            return true;
    }

    // 3. Rege: cele 8 patrate vecine
    Piece king = make_piece(by, KING);
    for (const auto& d : KING_DIRS) {
        int nf = f + d[0], nr = r + d[1];
        if (on_board(nf, nr) && squares[make_square(nf, nr)] == king)
            return true;
    }

    // 4. Piese care gliseaza. Mergem pe fiecare directie pana dam de prima
    //    piesa: daca e piesa potrivita a adversarului, patratul e atacat;
    //    oricum ar fi, ea blocheaza restul directiei.
    Piece queen = make_piece(by, QUEEN);

    Piece bishop = make_piece(by, BISHOP);
    for (const auto& d : DIAGONAL_DIRS) {
        int nf = f + d[0], nr = r + d[1];
        while (on_board(nf, nr)) {
            Piece p = squares[make_square(nf, nr)];
            if (p != EMPTY) {
                if (p == bishop || p == queen) return true;
                break;
            }
            nf += d[0];
            nr += d[1];
        }
    }

    Piece rook = make_piece(by, ROOK);
    for (const auto& d : STRAIGHT_DIRS) {
        int nf = f + d[0], nr = r + d[1];
        while (on_board(nf, nr)) {
            Piece p = squares[make_square(nf, nr)];
            if (p != EMPTY) {
                if (p == rook || p == queen) return true;
                break;
            }
            nf += d[0];
            nr += d[1];
        }
    }

    return false;
}

void Board::make_move(const Move& m) {
    // TODO: aplica mutarea pe tabla.
    //  1. Salveaza in `history` un UndoInfo cu starea curenta
    //     (piesa capturata, castling, ep_square, halfmove_clock).
    //  2. Muta piesa from -> to. Cazuri speciale:
    //     - FLAG_EN_PASSANT: pionul capturat NU e pe `to`, ci in spatele lui.
    //     - FLAG_CASTLE: muta si tura.
    //     - promotion: pune piesa noua in loc de pion.
    //  3. Actualizeaza ep_square (doar dupa FLAG_DOUBLE_PUSH), drepturile de rocada
    //     (daca s-a miscat/capturat regele sau o tura), halfmove_clock, fullmove_number.
    //  4. Schimba `side`.
    UndoInfo u;
    u.move = m;
    u.captured = squares[m.to];
    u.castling = castling;
    u.ep_square = ep_square;
    u.halfmove_clock = halfmove_clock;
    history.push_back(u);
}

void Board::unmake_move() {
    // TODO: exact inversul lui make_move, folosind ultimul UndoInfo din `history`.
    if (history.empty()) return;
    UndoInfo u = history.back();
    history.pop_back();
    castling = u.castling;
    ep_square = u.ep_square;
    halfmove_clock = u.halfmove_clock;
}
