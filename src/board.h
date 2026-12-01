#pragma once

#include <string>
#include <vector>
#include "types.h"

const std::string START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// Tot ce trebuie ca sa poti anula o mutare (unmake_move).
// Unele lucruri nu se pot deduce din mutare: ce piesa a fost capturata,
// ce drepturi de rocada erau inainte, unde era patratul de en passant etc.
struct UndoInfo {
    Move move;
    Piece captured;
    int castling;
    Square ep_square;
    int halfmove_clock;
};

// Reprezentare "mailbox": un array de 64 de patrate.
// Simpla si usor de depanat. Mai tarziu poti trece la bitboards pentru viteza.
class Board {
public:
    Piece squares[64];
    Color side = WHITE;          // cine e la mutare
    int castling = 0;            // combinatie de CastlingRight
    Square ep_square = NO_SQUARE;  // patratul pe care se poate captura en passant
    int halfmove_clock = 0;      // pentru regula celor 50 de mutari
    int fullmove_number = 1;

    Board();

    bool set_fen(const std::string& fen);  // false daca FEN-ul e invalid
    std::string get_fen() const;
    void print() const;

    Square find_king(Color c) const;

    // ---- TODO: de implementat de tine (Etapa 1) ----
    bool is_square_attacked(Square s, Color by) const;
    void make_move(const Move& m);
    void unmake_move();
    // ------------------------------------------------

    bool in_check(Color c) const;

private:
    std::vector<UndoInfo> history;
};
