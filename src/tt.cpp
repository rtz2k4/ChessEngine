#include "tt.h"

#include <vector>

// Tabela e un array simplu; pozitia cu hash-ul `key` sta la indexul
// key & mask (ultimii biti ai hash-ului). Doua pozitii diferite pot nimeri
// la acelasi index; de aceea pastram si cheia completa si o verificam.
static std::vector<TTEntry> table;
static uint64_t mask = 0;

void tt_resize(size_t mb) {
    size_t entries = mb * 1024 * 1024 / sizeof(TTEntry);
    size_t size = 1;
    while (size * 2 <= entries) size *= 2;  // cea mai mare putere a lui 2 care incape

    table.assign(size, TTEntry());
    mask = size - 1;
}

void tt_clear() {
    if (table.empty()) tt_resize(64);
    else table.assign(table.size(), TTEntry());
}

const TTEntry* tt_probe(uint64_t key) {
    if (table.empty()) tt_resize(64);
    const TTEntry& e = table[key & mask];
    return e.key == key && e.bound != BOUND_NONE ? &e : nullptr;
}

void tt_store(uint64_t key, int depth, int score, Bound bound, const Move& best) {
    if (table.empty()) tt_resize(64);
    TTEntry& e = table[key & mask];
    if (depth > 127) depth = 127;  // depth e tinut pe 8 biti

    // Politica de inlocuire: o pozitie diferita o inlocuieste mereu pe cea veche
    // (informatia noua e de obicei mai utila). Pentru ACEEASI pozitie nu
    // suprascriem o cautare mai adanca cu una mai putin adanca, decat daca
    // avem acum un scor exact.
    if (e.key == key && depth < e.depth && bound != BOUND_EXACT) return;

    // Daca n-am gasit o mutare buna acum, pastram mutarea veche a aceleiasi pozitii:
    // tot e cea mai buna candidata pentru ordonare.
    if (best.from != NO_SQUARE || e.key != key) e.best = best;

    e.key = key;
    e.score = score;
    e.depth = (int8_t)depth;
    e.bound = bound;
}
