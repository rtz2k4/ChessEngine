#include "search.h"

#include <chrono>
#include <iostream>
#include <string>
#include "evaluate.h"
#include "movegen.h"
#include "tt.h"

// Scorurile de mat sunt in jurul lui MATE: un mat in `ply` semimutari valoreaza
// MATE - ply, ca motorul sa prefere matul cel mai rapid (si sa-l amane pe cel primit).
static const int INF = 1000000;
static const int MATE = 100000;
static const int MAX_PLY = 128;

// ---------------------------------------------------------------------------
// Starea cautarii curente
// ---------------------------------------------------------------------------

typedef std::chrono::steady_clock Clock;

static Clock::time_point start_time;
static int64_t time_limit;  // ms; -1 = fara limita de timp
static bool stopped;        // devine true cand a expirat timpul
static uint64_t nodes;

static int64_t elapsed_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start_time).count();
}

// Citirea ceasului e relativ scumpa, asa ca o facem doar o data la 2048 de noduri.
static void check_time() {
    if (time_limit >= 0 && (nodes & 2047) == 0 && elapsed_ms() >= time_limit)
        stopped = true;
}

// ---------------------------------------------------------------------------
// Ordonarea mutarilor. Alpha-beta taie mult mai multe ramuri daca incercam
// intai mutarile bune. Regula MVV-LVA (Most Valuable Victim - Least Valuable
// Attacker): intai capturile, iar dintre ele cele care iau piesa cea mai
// valoroasa cu piesa cea mai ieftina (PxD inaintea lui DxP).
// ---------------------------------------------------------------------------

static int move_score(const Board& b, const Move& m) {
    int score = 0;
    if (m.flags & FLAG_CAPTURE) {
        PieceType victim = (m.flags & FLAG_EN_PASSANT) ? PAWN : type_of(b.squares[m.to]);
        PieceType attacker = type_of(b.squares[m.from]);
        score += 10000 + 10 * PIECE_VALUE[victim] - attacker;
    }
    if (m.promotion != NO_PIECE_TYPE) score += 8000 + PIECE_VALUE[m.promotion];
    return score;
}

static bool same_move(const Move& a, const Move& b) {
    return a.from == b.from && a.to == b.to && a.promotion == b.promotion;
}

// Sorteaza lista descrescator dupa scor (insertion sort: listele sunt mici).
// Mutarea din tabela de transpozitie (cea mai buna gasita data trecuta in
// pozitia asta) merge prima, inaintea oricarei capturi.
static void order_moves(const Board& b, MoveList& list, const Move& tt_move = Move()) {
    int scores[256];
    for (int i = 0; i < list.count; i++)
        scores[i] = same_move(list.moves[i], tt_move) ? 1000000 : move_score(b, list.moves[i]);

    for (int i = 1; i < list.count; i++) {
        Move m = list.moves[i];
        int s = scores[i];
        int j = i - 1;
        while (j >= 0 && scores[j] < s) {
            list.moves[j + 1] = list.moves[j];
            scores[j + 1] = scores[j];
            j--;
        }
        list.moves[j + 1] = m;
        scores[j + 1] = s;
    }
}

// ---------------------------------------------------------------------------
// Quiescence search. Daca ne-am opri exact la adancimea 0, am putea evalua o
// pozitie in mijlocul unui schimb (ex: tocmai am luat un cal cu dama, dar
// dama urmeaza sa fie luata). Asa ca la frunze continuam doar cu capturi si
// promovari, pana cand pozitia e "linistita".
// ---------------------------------------------------------------------------

static int quiescence(Board& b, int alpha, int beta, int ply) {
    nodes++;
    check_time();
    if (stopped) return 0;

    // "Stand pat": cel la mutare nu e obligat sa captureze, deci evaluarea
    // statica e o limita inferioara pentru scorul lui.
    int stand_pat = evaluate(b);
    if (ply >= MAX_PLY) return stand_pat;
    if (stand_pat >= beta) return beta;
    if (stand_pat > alpha) alpha = stand_pat;

    MoveList list;
    generate_pseudo_legal_moves(b, list);
    order_moves(b, list);

    Color us = b.side;
    for (int i = 0; i < list.count; i++) {
        const Move& m = list.moves[i];
        if (!(m.flags & FLAG_CAPTURE) && m.promotion == NO_PIECE_TYPE) continue;

        b.make_move(m);
        if (b.in_check(us)) {  // mutare ilegala: isi lasa regele in sah
            b.unmake_move();
            continue;
        }
        int score = -quiescence(b, -beta, -alpha, ply + 1);
        b.unmake_move();

        if (stopped) return 0;
        if (score >= beta) return beta;
        if (score > alpha) alpha = score;
    }
    return alpha;
}

// ---------------------------------------------------------------------------
// Scorurile de mat in tabela de transpozitie. In cautare, un mat e MATE - ply,
// adica depinde de cat de departe e de RADACINA. Dar aceeasi pozitie poate fi
// gasita la alt ply data viitoare. Asa ca in TT salvam distanta pana la mat
// masurata de la pozitia insasi (adunam ply), si o transformam inapoi la citire.
// ---------------------------------------------------------------------------

static int score_to_tt(int score, int ply) {
    if (score > MATE - MAX_PLY) return score + ply;
    if (score < -MATE + MAX_PLY) return score - ply;
    return score;
}

static int score_from_tt(int score, int ply) {
    if (score > MATE - MAX_PLY) return score - ply;
    if (score < -MATE + MAX_PLY) return score + ply;
    return score;
}

// ---------------------------------------------------------------------------
// Negamax cu alpha-beta. "Negamax": scorul e mereu din perspectiva celui la
// mutare, deci scorul meu = -(scorul adversarului dupa mutarea mea).
//   alpha = cel mai bun scor pe care il am deja garantat
//   beta  = scorul peste care adversarul nu ma lasa sa ajung (ar evita pozitia)
// Daca o mutare da scor >= beta, restul mutarilor nu mai conteaza (taietura beta).
// ---------------------------------------------------------------------------

static int negamax(Board& b, int depth, int alpha, int beta, int ply) {
    // Repetitie = remiza. Tratam deja PRIMA repetare ca remiza (nu asteptam a treia):
    // daca o pozitie se repeta o data, cine vrea remiza o poate repeta din nou,
    // asa ca nu are rost sa cautam mai departe. Asa motorul evita repetitiile
    // cand e in avantaj si le cauta cand e in dezavantaj.
    if (b.is_repetition()) return 0;

    bool in_check = b.in_check(b.side);

    // Extensie de sah: nu ne oprim cand regele e in sah, altfel quiescence
    // ar putea evalua o pozitie in care de fapt e mat.
    if (in_check) depth++;
    if (depth <= 0) return quiescence(b, alpha, beta, ply);

    nodes++;
    check_time();
    if (stopped) return 0;
    if (ply >= MAX_PLY) return evaluate(b);

    // Tabela de transpozitie: am mai cautat pozitia asta?
    Move tt_move;
    const TTEntry* tt = tt_probe(b.hash);
    if (tt) {
        tt_move = tt->best;  // chiar daca nu ajunge pentru o taietura, e o mutare buna de incercat prima

        // Rezultatul vechi il putem folosi direct doar daca a fost cautat cel putin
        // la fel de adanc ca acum. Si doar daca scorul salvat ne spune destul:
        if (tt->depth >= depth) {
            int s = score_from_tt(tt->score, ply);
            if (tt->bound == BOUND_EXACT) return s;
            if (tt->bound == BOUND_LOWER && s >= beta) return beta;    // e cel putin s >= beta
            if (tt->bound == BOUND_UPPER && s <= alpha) return alpha;  // e cel mult s <= alpha
        }
    }

    MoveList list;
    generate_legal_moves(b, list);
    if (list.count == 0) return in_check ? -MATE + ply : 0;  // mat sau pat
    if (b.halfmove_clock >= 100) return 0;                   // regula celor 50 de mutari

    order_moves(b, list, tt_move);

    int original_alpha = alpha;
    Move best_move;

    for (int i = 0; i < list.count; i++) {
        b.make_move(list.moves[i]);
        int score = -negamax(b, depth - 1, -beta, -alpha, ply + 1);
        b.unmake_move();

        if (stopped) return 0;
        if (score >= beta) {
            // Taietura beta: scorul real e cel putin beta.
            tt_store(b.hash, depth, score_to_tt(beta, ply), BOUND_LOWER, list.moves[i]);
            return beta;
        }
        if (score > alpha) {
            alpha = score;
            best_move = list.moves[i];
        }
    }

    // Daca vreo mutare a depasit alpha, stim scorul exact; altfel stim doar ca
    // pozitia valoreaza cel mult alpha (si nu avem o mutare "cea mai buna").
    Bound bound = (alpha > original_alpha) ? BOUND_EXACT : BOUND_UPPER;
    tt_store(b.hash, depth, score_to_tt(alpha, ply), bound, best_move);
    return alpha;
}

// ---------------------------------------------------------------------------
// Radacina: iterative deepening. Cautam la adancimea 1, apoi 2, 3, ...
// pana expira timpul. Pare risipa, dar fiecare iteratie e mult mai scurta
// decat urmatoarea, si mutarea cea mai buna de la iteratia precedenta,
// cautata prima, face alpha-beta mult mai eficient.
// ---------------------------------------------------------------------------

// Cat timp ne permitem pentru mutarea asta.
static int64_t allocate_time(const Board& b, const SearchLimits& lim) {
    if (lim.movetime >= 0) return lim.movetime;

    int64_t time = (b.side == WHITE) ? lim.wtime : lim.btime;
    int64_t inc  = (b.side == WHITE) ? lim.winc : lim.binc;
    if (time < 0) return -1;

    int moves_left = lim.movestogo > 0 ? lim.movestogo : 30;
    int64_t t = time / moves_left + inc / 2;
    if (t > time - 50) t = time - 50;  // pastram o rezerva, sa nu pierdem pe timp
    if (t < 10) t = 10;
    return t;
}

// Linia principala (PV): mutarea aleasa, raspunsul asteptat al adversarului,
// si tot asa. O reconstruim din TT: jucam mutarea cea mai buna, ne uitam in
// tabela ce mutare e cea mai buna in pozitia noua, o jucam si pe ea etc.
// Verificam ca fiecare mutare e legala (o intrare poate fi suprascrisa de alta
// pozitie cu acelasi index) si ne oprim la repetitii, ca sa nu ciclam.
static std::string get_pv(Board& b, const Move& first, int max_len) {
    std::string pv = first.to_uci();
    b.make_move(first);
    int played = 1;

    while (played < max_len) {
        const TTEntry* tt = tt_probe(b.hash);
        if (!tt || tt->best.from == NO_SQUARE || b.is_repetition()) break;

        MoveList legal;
        generate_legal_moves(b, legal);
        bool found = false;
        for (int i = 0; i < legal.count; i++) {
            if (same_move(legal.moves[i], tt->best)) {
                found = true;
                pv += " " + legal.moves[i].to_uci();
                b.make_move(legal.moves[i]);
                played++;
                break;
            }
        }
        if (!found) break;
    }

    while (played-- > 0) b.unmake_move();
    return pv;
}

static void print_info(Board& b, int depth, int score, const Move& best) {
    int64_t ms = elapsed_ms();
    std::cout << "info depth " << depth << " score ";
    if (score > MATE - MAX_PLY)
        std::cout << "mate " << (MATE - score + 1) / 2;
    else if (score < -MATE + MAX_PLY)
        std::cout << "mate -" << (MATE + score) / 2;
    else
        std::cout << "cp " << score;
    std::cout << " nodes " << nodes << " time " << ms
              << " nps " << (ms > 0 ? nodes * 1000 / ms : 0)
              << " pv " << get_pv(b, best, depth) << std::endl;
}

Move search(Board& b, const SearchLimits& limits) {
    start_time = Clock::now();
    time_limit = allocate_time(b, limits);
    stopped = false;
    nodes = 0;

    MoveList root;
    generate_legal_moves(b, root);
    if (root.count == 0) return Move();
    order_moves(b, root);

    Move best = root.moves[0];
    if (root.count == 1) return best;  // o singura mutare: nu are rost sa ne gandim

    for (int depth = 1; depth <= limits.depth && depth < MAX_PLY; depth++) {
        int alpha = -INF;
        int best_index = -1;

        for (int i = 0; i < root.count; i++) {
            b.make_move(root.moves[i]);
            int score = -negamax(b, depth - 1, -INF, -alpha, 1);
            b.unmake_move();

            if (stopped) break;
            if (score > alpha) {
                alpha = score;
                best_index = i;
            }
        }

        // Daca timpul a expirat in mijlocul iteratiei, rezultatul ei e partial.
        // Totusi, prima mutare cautata e cea mai buna de la iteratia trecuta,
        // asa ca orice mutare gasita intre timp ca fiind mai buna e de incredere.
        if (best_index >= 0) {
            best = root.moves[best_index];

            // Mutam cea mai buna mutare pe primul loc, pentru iteratia urmatoare.
            for (int i = best_index; i > 0; i--) root.moves[i] = root.moves[i - 1];
            root.moves[0] = best;
        }
        if (stopped) break;

        // Iteratia s-a terminat complet: salvam si radacina in TT.
        tt_store(b.hash, depth, alpha, BOUND_EXACT, best);

        print_info(b, depth, alpha, best);

        if (alpha > MATE - MAX_PLY) break;  // am gasit un mat, nu mai cautam
        // O iteratie noua dureaza de cateva ori mai mult decat cea veche:
        // daca am consumat deja jumatate din timp, nu o mai incepem.
        if (time_limit >= 0 && elapsed_ms() >= time_limit / 2) break;
    }
    return best;
}
