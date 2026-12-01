#include "types.h"

std::string square_to_string(Square s) {
    if (s < 0 || s > 63) return "-";
    std::string str;
    str += char('a' + file_of(s));
    str += char('1' + rank_of(s));
    return str;
}

Square string_to_square(const std::string& str) {
    if (str.size() != 2) return NO_SQUARE;
    int file = str[0] - 'a';
    int rank = str[1] - '1';
    if (file < 0 || file > 7 || rank < 0 || rank > 7) return NO_SQUARE;
    return make_square(file, rank);
}

std::string Move::to_uci() const {
    std::string s = square_to_string(from) + square_to_string(to);
    if (promotion != NO_PIECE_TYPE) s += "pnbrqk"[promotion];
    return s;
}
