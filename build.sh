#!/bin/sh
g++ -std=c++14 -O2 -Wall -Wextra -o chess src/main.cpp src/types.cpp src/board.cpp src/movegen.cpp src/perft.cpp src/evaluate.cpp src/search.cpp src/tt.cpp || { echo "Build esuat."; exit 1; }
echo "Build reusit: ./chess"
