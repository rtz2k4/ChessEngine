#!/bin/bash
# Compara versiunea curenta a engine-ului (fisierele din src/, inclusiv
# modificarile necomise) cu o versiune mai veche, dintr-un commit git.
# Cele doua versiuni joaca partide una contra alteia cu fastchess, iar la
# final afli diferenta de Elo.
#
# Folosire:
#   tools/compare.sh               # versiunea curenta vs ultimul commit (HEAD)
#   tools/compare.sh 054977b       # versiunea curenta vs un commit anume
#   tools/compare.sh HEAD~1        # vs commit-ul de dinainte de HEAD
#
# Variabile optionale (se pun in fata comenzii, ex: TC=5+0.05 tools/compare.sh):
#   TC=10+0.1        controlul de timp: 10 secunde + 0.1 secunde pe mutare
#   ROUNDS=1000      numar maxim de perechi de partide (SPRT se opreste de obicei mai devreme)
#   CONCURRENCY=3    cate partide in paralel (implicit: numarul de nuclee - 1)
#   FASTCHESS=...    calea catre executabilul fastchess
#
# Testul folosit e SPRT: se opreste singur cand e destul de sigur ca noua
# versiune e mai buna cu cel putin ~10 Elo (H1 acceptat) sau ca nu e mai buna
# deloc (H0 acceptat). Daca il opresti mai devreme cu Ctrl+C, uita-te la
# "Elo" si la marja de eroare (+/-) din ultimul raport.

set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BASE="${1:-HEAD}"
TC="${TC:-10+0.1}"
ROUNDS="${ROUNDS:-1000}"
CONCURRENCY="${CONCURRENCY:-$(( $(nproc) > 1 ? $(nproc) - 1 : 1 ))}"
OUT="$ROOT/tools/out"
CXX_FLAGS="-std=c++14 -O2"

# fastchess: din variabila FASTCHESS, din PATH, din proiect sau de langa proiect
if [ -z "${FASTCHESS:-}" ]; then
    if command -v fastchess >/dev/null; then
        FASTCHESS="$(command -v fastchess)"
    elif [ -x "$ROOT/fastchess/fastchess" ]; then
        FASTCHESS="$ROOT/fastchess/fastchess"
    else
        FASTCHESS="$ROOT/../fastchess/fastchess"
    fi
fi
if [ ! -x "$FASTCHESS" ]; then
    echo "Nu gasesc fastchess (am cautat in PATH, in $ROOT/fastchess si in $ROOT/../fastchess)."
    echo "Instaleaza-l (vezi README, sectiunea Testing) sau seteaza FASTCHESS=/cale/catre/fastchess."
    exit 1
fi

mkdir -p "$OUT"

# 1. Versiunea noua: codul din src/, asa cum e acum pe disc.
echo "Compilez versiunea curenta..."
g++ $CXX_FLAGS -o "$OUT/chess-new" "$ROOT"/src/*.cpp

# 2. Versiunea veche: extragem src/ din commit-ul cerut intr-un folder temporar.
echo "Compilez versiunea de baza ($BASE)..."
BASE_HASH="$(git -C "$ROOT" rev-parse --short "$BASE")"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
git -C "$ROOT" archive "$BASE_HASH" src | tar -x -C "$TMP"
g++ $CXX_FLAGS -o "$OUT/chess-base" "$TMP"/src/*.cpp

if git -C "$ROOT" diff --quiet "$BASE_HASH" -- src; then
    echo "Atentie: src/ e identic cu $BASE_HASH. Rezultatul ar trebui sa fie ~0 Elo"
    echo "(util doar ca test ca totul functioneaza)."
fi

# 3. Deschiderile: din tools/openings.txt generam pozitii EPD, folosind
#    chiar engine-ul ca sa joace mutarile si sa afiseze FEN-ul.
OPENINGS="$OUT/openings.epd"
EXPECTED="$(grep -cv '^\s*\(#\|$\)' "$ROOT/tools/openings.txt")"
{
    grep -v '^\s*\(#\|$\)' "$ROOT/tools/openings.txt" | while read -r line; do
        printf 'position startpos moves %s\nd\n' "$line"
    done
    echo quit
} | "$OUT/chess-new" > "$TMP/openings.log"

if grep -q "Mutare ilegala" "$TMP/openings.log"; then
    echo "Eroare: o deschidere din tools/openings.txt contine o mutare ilegala:"
    grep "Mutare ilegala" "$TMP/openings.log"
    exit 1
fi
# Linia "FEN: <fen>" -> primele 4 campuri ale FEN-ului (formatul EPD)
grep '^FEN:' "$TMP/openings.log" | cut -d' ' -f2-5 > "$OPENINGS"
if [ "$(wc -l < "$OPENINGS")" -ne "$EXPECTED" ]; then
    echo "Eroare: am generat $(wc -l < "$OPENINGS") pozitii, asteptam $EXPECTED."
    exit 1
fi

# 4. Meciul.
PGN="$OUT/games-$(date +%Y%m%d-%H%M%S).pgn"
echo
echo "Meci: curent vs $BASE_HASH | timp $TC | $CONCURRENCY partide in paralel"
echo "Partidele se salveaza in $PGN"
echo

"$FASTCHESS" \
    -engine cmd="$OUT/chess-new" name=new \
    -engine cmd="$OUT/chess-base" name="base-$BASE_HASH" \
    -each proto=uci tc="$TC" \
    -openings file="$OPENINGS" format=epd order=random \
    -games 2 -repeat -rounds "$ROUNDS" \
    -concurrency "$CONCURRENCY" \
    -sprt elo0=0 elo1=10 alpha=0.05 beta=0.05 \
    -recover \
    -pgnout file="$PGN"
