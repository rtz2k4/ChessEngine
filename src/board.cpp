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
// Hashing Zobrist. Fiecare "ingredient" al pozitiei primeste un numar aleator
// de 64 de biti: fiecare piesa pe fiecare patrat, "negrul la mutare", fiecare
// combinatie de rocade, fiecare coloana de en passant. Hash-ul pozitiei e XOR
// intre numerele ingredientelor prezente. Avantajul: cand muti o piesa nu
// recalculezi tot, ci doar faci XOR cu cheia veche (o scoti) si cu cea noua
// (o adaugi), pentru ca x ^ k ^ k == x.
// ---------------------------------------------------------------------------

struct ZobristKeys {
    uint64_t piece[12][64];
    uint64_t black_to_move;
    uint64_t castling[16];
    uint64_t ep_file[8];

    ZobristKeys() {
        // Generator pseudo-aleator simplu (splitmix64) cu seed fix, ca hash-urile
        // sa fie aceleasi la fiecare rulare (util la depanare).
        uint64_t seed = 0x9E3779B97F4A7C15ULL;
        auto next = [&seed]() {
            uint64_t z = (seed += 0x9E3779B97F4A7C15ULL);
            z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
            z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
            return z ^ (z >> 31);
        };
        for (int p = 0; p < 12; p++)
            for (int s = 0; s < 64; s++) piece[p][s] = next();
        black_to_move = next();
        for (int i = 0; i < 16; i++) castling[i] = next();
        for (int f = 0; f < 8; f++) ep_file[f] = next();
    }
};

static const ZobristKeys ZOBRIST;

// En passant intra in hash doar daca cel la mutare chiar are un pion care poate
// captura pe ep_square. Altfel, pozitia dupa e2e4 (cu ep pe e3) ar parea diferita
// de aceeasi pozitie aparuta mai tarziu fara ep, si am rata repetitii.
static uint64_t ep_key(const Board& b) {
    if (b.ep_square == NO_SQUARE) return 0;
    int f = file_of(b.ep_square);
    // Pionii care ar putea captura stau langa pionul care tocmai a avansat dublu.
    Square pushed = (b.side == WHITE) ? b.ep_square - 8 : b.ep_square + 8;
    Piece our_pawn = make_piece(b.side, PAWN);
    if ((f > 0 && b.squares[pushed - 1] == our_pawn) || (f < 7 && b.squares[pushed + 1] == our_pawn))
        return ZOBRIST.ep_file[f];
    return 0;
}

uint64_t Board::compute_hash() const {
    uint64_t h = 0;
    for (int s = 0; s < 64; s++)
        if (squares[s] != EMPTY) h ^= ZOBRIST.piece[squares[s]][s];
    if (side == BLACK) h ^= ZOBRIST.black_to_move;
    h ^= ZOBRIST.castling[castling];
    h ^= ep_key(*this);
    return h;
}

bool Board::is_repetition() const {
    // history[i].hash e pozitia de dinainte de mutarea i. Pozitiile cu acelasi
    // jucator la mutare sunt la 2, 4, 6... semimutari in urma. Ne oprim la ultima
    // mutare ireversibila (captura sau mutare de pion, cand halfmove_clock a
    // devenit 0): pozitiile de dinaintea ei nu se mai pot repeta.
    int n = (int)history.size();
    for (int i = n - 2; i >= 0 && i >= n - halfmove_clock; i -= 2)
        if (history[i].hash == hash) return true;
    return false;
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
    b.hash = b.compute_hash();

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
// Atacuri, make_move / unmake_move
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

// Pentru fiecare patrat: ce drepturi de rocada RAMAN daca o piesa pleaca de pe el
// sau e capturata pe el. Regele pe e1 / e8 sterge ambele drepturi ale culorii lui,
// o tura de pe colt sterge dreptul ei. Restul patratelor nu schimba nimic (15 = toti bitii).
static int castling_mask(Square s) {
    switch (s) {
        case 4:  return 15 & ~(WHITE_OO | WHITE_OOO);  // e1
        case 7:  return 15 & ~WHITE_OO;                // h1
        case 0:  return 15 & ~WHITE_OOO;               // a1
        case 60: return 15 & ~(BLACK_OO | BLACK_OOO);  // e8
        case 63: return 15 & ~BLACK_OO;                // h8
        case 56: return 15 & ~BLACK_OOO;               // a8
        default: return 15;
    }
}

void Board::make_move(const Move& m) {
    Piece moving = squares[m.from];
    Color us = side;

    // Patratul din spatele lui `to` (din perspectiva celui care muta):
    // acolo sta pionul capturat la en passant, si acolo e noul ep_square dupa un pas dublu.
    Square behind = (us == WHITE) ? m.to - 8 : m.to + 8;

    // 1. Salvam starea ca s-o putem reface in unmake_move.
    UndoInfo u;
    u.move = m;
    u.captured = (m.flags & FLAG_EN_PASSANT) ? squares[behind] : squares[m.to];
    u.castling = castling;
    u.ep_square = ep_square;
    u.halfmove_clock = halfmove_clock;
    u.hash = hash;
    history.push_back(u);

    // Scoatem din hash en passant-ul si rocadele vechi; le adaugam pe cele noi la final.
    hash ^= ep_key(*this);
    hash ^= ZOBRIST.castling[castling];

    // 2. Mutam piesa (si actualizam hash-ul pentru fiecare piesa care se misca).
    Piece placed = (m.promotion != NO_PIECE_TYPE) ? make_piece(us, m.promotion) : moving;
    Square captured_sq = (m.flags & FLAG_EN_PASSANT) ? behind : m.to;

    if (u.captured != EMPTY) hash ^= ZOBRIST.piece[u.captured][captured_sq];
    hash ^= ZOBRIST.piece[moving][m.from];
    hash ^= ZOBRIST.piece[placed][m.to];

    if (m.flags & FLAG_EN_PASSANT) squares[behind] = EMPTY;

    squares[m.to] = placed;
    squares[m.from] = EMPTY;

    if (m.flags & FLAG_CASTLE) {
        // Regele a mers doua patrate; tura sare peste el.
        // Rocada mica: tura de pe h -> f. Rocada mare: tura de pe a -> d.
        Square rook_from, rook_to;
        if (file_of(m.to) == 6) {  // g1 / g8
            rook_from = m.to + 1;
            rook_to = m.to - 1;
        } else {                   // c1 / c8
            rook_from = m.to - 2;
            rook_to = m.to + 1;
        }
        Piece rook = squares[rook_from];
        hash ^= ZOBRIST.piece[rook][rook_from] ^ ZOBRIST.piece[rook][rook_to];
        squares[rook_to] = rook;
        squares[rook_from] = EMPTY;
    }

    // 3. Actualizam restul starii.
    ep_square = (m.flags & FLAG_DOUBLE_PUSH) ? behind : NO_SQUARE;

    castling &= castling_mask(m.from) & castling_mask(m.to);

    if (type_of(moving) == PAWN || u.captured != EMPTY)
        halfmove_clock = 0;
    else
        halfmove_clock++;

    if (us == BLACK) fullmove_number++;

    // 4. Schimbam partea la mutare.
    side = opposite(us);

    // 5. Adaugam in hash starea noua: cine muta, rocadele, en passant-ul
    //    (ep_key depinde de `side`, de aceea vine dupa schimbarea partii).
    hash ^= ZOBRIST.black_to_move;
    hash ^= ZOBRIST.castling[castling];
    hash ^= ep_key(*this);
}

void Board::unmake_move() {
    if (history.empty()) return;
    UndoInfo u = history.back();
    history.pop_back();
    const Move& m = u.move;

    // 1. Partea care a mutat e cea de dinainte. Ultima mutare a negrului
    //    crescuse fullmove_number, asa ca il scadem la loc.
    side = opposite(side);
    Color us = side;
    if (us == BLACK) fullmove_number--;

    // 2. Mutam piesa inapoi. La promovare, pe `from` revine un pion, nu piesa noua.
    Piece moved = squares[m.to];
    squares[m.from] = (m.promotion != NO_PIECE_TYPE) ? make_piece(us, PAWN) : moved;

    // 3. Punem la loc piesa capturata. La en passant ea sta in spatele lui `to`,
    //    iar `to` ramane gol.
    if (m.flags & FLAG_EN_PASSANT) {
        Square behind = (us == WHITE) ? m.to - 8 : m.to + 8;
        squares[behind] = u.captured;
        squares[m.to] = EMPTY;
    } else {
        squares[m.to] = u.captured;  // EMPTY daca nu a fost captura
    }

    // 4. La rocada mutam si tura inapoi (aceleasi patrate ca in make_move).
    if (m.flags & FLAG_CASTLE) {
        Square rook_from, rook_to;
        if (file_of(m.to) == 6) {
            rook_from = m.to + 1;
            rook_to = m.to - 1;
        } else {
            rook_from = m.to - 2;
            rook_to = m.to + 1;
        }
        squares[rook_from] = squares[rook_to];
        squares[rook_to] = EMPTY;
    }

    // 5. Restul starii vine direct din UndoInfo, inclusiv hash-ul.
    castling = u.castling;
    ep_square = u.ep_square;
    halfmove_clock = u.halfmove_clock;
    hash = u.hash;
}
