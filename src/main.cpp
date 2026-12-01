#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "board.h"
#include "movegen.h"
#include "perft.h"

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
            // position startpos
            // position fen <fen>
            // TODO (Etapa 2): suport pentru "... moves e2e4 e7e5"
            std::string type;
            ss >> type;
            if (type == "startpos") {
                board.set_fen(START_FEN);
            } else if (type == "fen") {
                std::string fen, part;
                for (int i = 0; i < 6 && ss >> part; i++) {
                    if (part == "moves") break;
                    fen += (i ? " " : "") + part;
                }
                if (!board.set_fen(fen)) std::cout << "FEN invalid\n";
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
