#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "board.h"
#include "movegen.h"
#include "perft.h"

// Transforma o mutare in format UCI ("e2e4", "e7e8q") intr-un Move.
// O cautam printre mutarile legale, asa ca flag-urile (captura, en passant,
// rocada) vin gata completate de generator. Intoarce false daca mutarea nu e legala.
static bool parse_uci_move(Board& board, const std::string& text, Move& out) {
    MoveList list;
    generate_legal_moves(board, list);
    for (int i = 0; i < list.count; i++) {
        if (list.moves[i].to_uci() == text) {
            out = list.moves[i];
            return true;
        }
    }
    return false;
}

// Bucla de comenzi. Accepta cateva comenzi de depanare si, de la inceput,
// partea minima din protocolul UCI ca sa poti conecta engine-ul la un GUI.
int main() {
    Board board;
    board.set_fen(START_FEN);

    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "uci") {
            std::cout << "id name ChessEngine\n";
            std::cout << "id author Numele Tau\n";
            std::cout << "uciok\n";
        } else if (cmd == "isready") {
            std::cout << "readyok\n";
        } else if (cmd == "position") {
            // position startpos [moves e2e4 e7e5 ...]
            // position fen <fen> [moves e2e4 e7e5 ...]
            std::string type, token;
            ss >> type;
            bool ok = false;
            if (type == "startpos") {
                ok = board.set_fen(START_FEN);
                ss >> token;  // "moves", daca urmeaza mutari
            } else if (type == "fen") {
                // FEN-ul tine pana la "moves" sau pana la sfarsitul liniei.
                std::string fen;
                while (ss >> token && token != "moves") fen += (fen.empty() ? "" : " ") + token;
                ok = board.set_fen(fen);
                if (!ok) std::cout << "FEN invalid\n";
            } else {
                std::cout << "Folosire: position startpos|fen <fen> [moves ...]\n";
            }

            // Jucam mutarile pe rand. La prima mutare ilegala ne oprim.
            if (ok && token == "moves") {
                std::string text;
                while (ss >> text) {
                    Move m;
                    if (!parse_uci_move(board, text, m)) {
                        std::cout << "Mutare ilegala: " << text << "\n";
                        break;
                    }
                    board.make_move(m);
                }
            }
        } else if (cmd == "go") {
            // TODO (Etapa 3): cautare. Deocamdata alege prima mutare legala.
            MoveList list;
            generate_legal_moves(board, list);
            std::cout << "bestmove " << (list.count ? list.moves[0].to_uci() : "0000") << "\n";
        } else if (cmd == "d") {
            board.print();
        } else if (cmd == "moves") {
            MoveList list;
            generate_legal_moves(board, list);
            for (int i = 0; i < list.count; i++) std::cout << list.moves[i].to_uci() << " ";
            std::cout << "\n(" << list.count << " mutari)\n";
        } else if (cmd == "perft") {
            int depth = 1;
            std::string d;
            if (ss >> d) depth = std::atoi(d.c_str());
            perft_divide(board, depth);
        } else if (cmd == "perftsuite") {
            perft_suite();
        } else if (cmd == "quit") {
            break;
        } else if (!cmd.empty()) {
            std::cout << "Comanda necunoscuta: " << cmd << "\n";
        }
        std::cout.flush();
    }
    return 0;
}
