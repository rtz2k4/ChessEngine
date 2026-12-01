#include "movegen.h"

void generate_pseudo_legal_moves(const Board& b, MoveList& list) {
    list.clear();
    // TODO (Etapa 1): pentru fiecare patrat cu o piesa de culoarea b.side:
    //
    //  PION:  - un pas inainte, daca e liber
    //         - doi pasi de pe linia de start, daca ambele patrate sunt libere (FLAG_DOUBLE_PUSH)
    //         - capturi pe diagonala (FLAG_CAPTURE)
    //         - en passant pe b.ep_square (FLAG_EN_PASSANT)
    //         - pe ultima linie: 4 mutari separate, cate una pentru fiecare promovare (N, B, R, Q)
    //  CAL:   8 sarituri (+-1, +-2) / (+-2, +-1)
    //  NEBUN, TURA, DAMA: "glisare" pe directii pana la margine sau pana la o piesa
    //         (daca e piesa adversa, adaugi captura si te opresti)
    //  REGE:  8 patrate vecine + rocadele (FLAG_CASTLE). Pentru rocada verifica:
    //         - dreptul de rocada exista in b.castling
    //         - patratele dintre rege si tura sunt goale
    //         - regele NU e in sah, si nu trece printr-un patrat atacat
    //
    // Sfat: lucreaza cu (file, rank) si verifica 0 <= file, rank <= 7,
    // ca sa nu iesi de pe tabla.
    (void)b;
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
