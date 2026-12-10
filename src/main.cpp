#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#include "board.h"
#include "movegen.h"
#include "perft.h"
#include "evaluate.h"
#include "search.h"
#include "tt.h"

static const int DEFAULT_HASH_MB = 64;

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
    tt_resize(DEFAULT_HASH_MB);

    std::string line;
    while (std::getline(std::cin, line)) {
        std::istringstream ss(line);
        std::string cmd;
        ss >> cmd;

        if (cmd == "uci") {
            std::cout << "id name ChessEngine\n";
            std::cout << "id author Numele Tau\n";
            std::cout << "option name Hash type spin default " << DEFAULT_HASH_MB << " min 1 max 4096\n";
            std::cout << "uciok\n";
        } else if (cmd == "setoption") {
            // setoption name Hash value 128  -> marimea tabelei de transpozitie, in MB
            std::string word, name, value;
            while (ss >> word) {
                if (word == "name") ss >> name;
                else if (word == "value") ss >> value;
            }
            if (name == "Hash" && !value.empty()) {
                int mb = std::atoi(value.c_str());
                if (mb >= 1 && mb <= 4096) tt_resize(mb);
            }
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
        } else if (cmd == "ucinewgame") {
            board.set_fen(START_FEN);
            tt_clear();  // pozitiile din partida veche nu mai sunt utile
        } else if (cmd == "go") {
            // go [depth N] [movetime ms] [wtime ms] [btime ms] [winc ms] [binc ms] [movestogo N]
            SearchLimits limits;
            std::string key;
            while (ss >> key) {
                if (key == "depth") ss >> limits.depth;
                else if (key == "movetime") ss >> limits.movetime;
                else if (key == "wtime") ss >> limits.wtime;
                else if (key == "btime") ss >> limits.btime;
                else if (key == "winc") ss >> limits.winc;
                else if (key == "binc") ss >> limits.binc;
                else if (key == "movestogo") ss >> limits.movestogo;
            }
            // Fara nicio limita (ex: "go" sau "go infinite") am cauta la nesfarsit,
            // pentru ca deocamdata nu putem citi "stop" in timpul cautarii.
            // Asa ca punem o limita implicita de 5 secunde.
            bool has_limit = limits.depth != SearchLimits().depth || limits.movetime >= 0 ||
                             limits.wtime >= 0 || limits.btime >= 0;
            if (!has_limit) limits.movetime = 5000;

            Move best = search(board, limits);
            std::cout << "bestmove " << (best.from != NO_SQUARE ? best.to_uci() : "0000") << "\n";
        } else if (cmd == "eval") {
            std::cout << "Evaluare (pentru cel la mutare): " << evaluate(board) << " cp\n";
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
