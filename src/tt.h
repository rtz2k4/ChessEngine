#pragma once

#include <cstddef>
#include <cstdint>
#include "types.h"

// ---------------------------------------------------------------------------
// Tabela de transpozitie (TT). Aceeasi pozitie apare des pe drumuri diferite
// (ex: 1.Nf3 Nf6 2.Nc3 si 1.Nc3 Nf6 2.Nf3). O data cautata, pozitia e salvata
// aici dupa hash-ul ei Zobrist, cu scorul, adancimea si cea mai buna mutare,
// ca s-o putem refolosi in loc s-o cautam din nou.
// ---------------------------------------------------------------------------

// Ce fel de scor e salvat. Din cauza taieturilor alpha-beta nu stim mereu
// scorul exact, ci uneori doar o limita:
enum Bound : uint8_t {
    BOUND_NONE  = 0,
    BOUND_EXACT = 1,  // scorul exact (a fost intre alpha si beta)
    BOUND_LOWER = 2,  // scorul e cel putin atat (a avut loc o taietura beta)
    BOUND_UPPER = 3   // scorul e cel mult atat (nicio mutare n-a depasit alpha)
};

struct TTEntry {
    uint64_t key = 0;       // hash-ul complet, ca sa stim ca e chiar pozitia noastra
    Move best;              // cea mai buna mutare gasita (sau goala)
    int32_t score = 0;
    int8_t depth = -1;      // la ce adancime a fost cautata pozitia
    Bound bound = BOUND_NONE;
};

// Aloca tabela (in MB) si o goleste. Dimensiunea se rotunjeste la o putere a lui 2.
void tt_resize(size_t mb);

// Goleste tabela (la "ucinewgame").
void tt_clear();

// Intoarce intrarea pentru `key` daca exista, altfel nullptr.
const TTEntry* tt_probe(uint64_t key);

// Salveaza o pozitie. Scorul trebuie dat deja ajustat pentru mat (vezi search.cpp).
void tt_store(uint64_t key, int depth, int score, Bound bound, const Move& best);
