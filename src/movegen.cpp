#include "movegen.h"

// Lucram cu (file, rank) si verificam marginile tablei la fiecare pas.
static bool on_board(int file, int rank) {
    return file >= 0 && file <= 7 && rank >= 0 && rank <= 7;
}

// Directii ca perechi (pas pe coloana, pas pe linie)
static const int KNIGHT_DIRS[8][2]   = {{1, 2}, {2, 1}, {2, -1}, {1, -2}, {-1, -2}, {-2, -1}, {-2, 1}, {-1, 2}};
static const int KING_DIRS[8][2]     = {{1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}, {0, -1}, {1, -1}};
static const int DIAGONAL_DIRS[4][2] = {{1, 1}, {1, -1}, {-1, 1}, {-1, -1}};
static const int STRAIGHT_DIRS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};

// Adauga o mutare de pion; daca ajunge pe ultima linie, o transforma in
// 4 mutari separate, cate una pentru fiecare piesa de promovare.
static void add_pawn_move(MoveList& list, Square from, Square to, int flags, int last_rank) {
    if (rank_of(to) == last_rank) {
        list.add(Move(from, to, flags, QUEEN));
        list.add(Move(from, to, flags, ROOK));
        list.add(Move(from, to, flags, BISHOP));
        list.add(Move(from, to, flags, KNIGHT));
    } else {
        list.add(Move(from, to, flags));
    }
}

static void gen_pawn_moves(const Board& b, Square from, MoveList& list) {
    Color us = b.side;
    int f = file_of(from), r = rank_of(from);
    int dir        = (us == WHITE) ? 1 : -1;  // pionii albi urca, cei negri coboara
    int start_rank = (us == WHITE) ? 1 : 6;
    int last_rank  = (us == WHITE) ? 7 : 0;

    // 1. Un pas inainte (si, de pe linia de start, doi pasi)
    int nr = r + dir;
    if (on_board(f, nr) && b.squares[make_square(f, nr)] == EMPTY) {
        add_pawn_move(list, from, make_square(f, nr), FLAG_NONE, last_rank);

        int nr2 = r + 2 * dir;
        if (r == start_rank && b.squares[make_square(f, nr2)] == EMPTY)
            list.add(Move(from, make_square(f, nr2), FLAG_DOUBLE_PUSH));
    }

    // 2. Capturi pe diagonala, inclusiv en passant
    for (int df = -1; df <= 1; df += 2) {
        int nf = f + df;
        if (!on_board(nf, nr)) continue;
        Square to = make_square(nf, nr);

        if (color_of(b.squares[to]) == opposite(us))
            add_pawn_move(list, from, to, FLAG_CAPTURE, last_rank);
        else if (to == b.ep_square)
            list.add(Move(from, to, FLAG_CAPTURE | FLAG_EN_PASSANT));
    }
}

// Cal si rege: cate un singur pas in fiecare directie.
static void gen_step_moves(const Board& b, Square from, const int dirs[8][2], MoveList& list) {
    int f = file_of(from), r = rank_of(from);
    for (int i = 0; i < 8; i++) {
        int nf = f + dirs[i][0], nr = r + dirs[i][1];
        if (!on_board(nf, nr)) continue;
        Square to = make_square(nf, nr);
        Piece p = b.squares[to];
        if (p == EMPTY)
            list.add(Move(from, to));
        else if (color_of(p) != b.side)
            list.add(Move(from, to, FLAG_CAPTURE));
    }
}

// Nebun, tura, dama: glisam pe fiecare directie pana la margine sau pana
// la prima piesa. Daca e piesa adversa, o putem captura; oricum ne oprim.
static void gen_slider_moves(const Board& b, Square from, const int dirs[4][2], MoveList& list) {
    int f = file_of(from), r = rank_of(from);
    for (int i = 0; i < 4; i++) {
        int nf = f + dirs[i][0], nr = r + dirs[i][1];
        while (on_board(nf, nr)) {
            Square to = make_square(nf, nr);
            Piece p = b.squares[to];
            if (p == EMPTY) {
                list.add(Move(from, to));
            } else {
                if (color_of(p) != b.side) list.add(Move(from, to, FLAG_CAPTURE));
                break;
            }
            nf += dirs[i][0];
            nr += dirs[i][1];
        }
    }
}

// Rocade. Verificam aici si sahurile, pentru ca generate_legal_moves verifica
// doar patratul final al regelui, nu si pe cel peste care trece.
static void gen_castling_moves(const Board& b, MoveList& list) {
    Color us = b.side, them = opposite(us);
    int oo  = (us == WHITE) ? WHITE_OO : BLACK_OO;
    int ooo = (us == WHITE) ? WHITE_OOO : BLACK_OOO;
    int r   = (us == WHITE) ? 0 : 7;
    Square e = make_square(4, r);

    if (!(b.castling & (oo | ooo))) return;
    if (b.squares[e] != make_piece(us, KING)) return;
    if (b.is_square_attacked(e, them)) return;  // nu poti face rocada din sah

    Piece rook = make_piece(us, ROOK);

    // Rocada mica: f si g goale si neatacate, tura pe h
    Square f_sq = make_square(5, r), g_sq = make_square(6, r);
    if ((b.castling & oo) && b.squares[make_square(7, r)] == rook &&
        b.squares[f_sq] == EMPTY && b.squares[g_sq] == EMPTY &&
        !b.is_square_attacked(f_sq, them) && !b.is_square_attacked(g_sq, them))
        list.add(Move(e, g_sq, FLAG_CASTLE));

    // Rocada mare: b, c, d goale; doar c si d trebuie sa fie neatacate
    // (regele nu trece prin b, doar tura)
    Square b_sq = make_square(1, r), c_sq = make_square(2, r), d_sq = make_square(3, r);
    if ((b.castling & ooo) && b.squares[make_square(0, r)] == rook &&
        b.squares[b_sq] == EMPTY && b.squares[c_sq] == EMPTY && b.squares[d_sq] == EMPTY &&
        !b.is_square_attacked(c_sq, them) && !b.is_square_attacked(d_sq, them))
        list.add(Move(e, c_sq, FLAG_CASTLE));
}

void generate_pseudo_legal_moves(const Board& b, MoveList& list) {
    list.clear();
    for (Square s = 0; s < 64; s++) {
        Piece p = b.squares[s];
        if (color_of(p) != b.side) continue;

        switch (type_of(p)) {
            case PAWN:   gen_pawn_moves(b, s, list); break;
            case KNIGHT: gen_step_moves(b, s, KNIGHT_DIRS, list); break;
            case BISHOP: gen_slider_moves(b, s, DIAGONAL_DIRS, list); break;
            case ROOK:   gen_slider_moves(b, s, STRAIGHT_DIRS, list); break;
            case QUEEN:
                gen_slider_moves(b, s, DIAGONAL_DIRS, list);
                gen_slider_moves(b, s, STRAIGHT_DIRS, list);
                break;
            case KING:   gen_step_moves(b, s, KING_DIRS, list); break;
            default: break;
        }
    }
    gen_castling_moves(b, list);
}

void generate_legal_moves(Board& b, MoveList& list) {
    MoveList pseudo;
    generate_pseudo_legal_moves(b, pseudo);

    list.clear();
    Color us = b.side;
    for (int i = 0; i < pseudo.count; i++) {
        b.make_move(pseudo.moves[i]);
        if (!b.in_check(us)) list.add(pseudo.moves[i]);
        b.unmake_move();
    }
}
