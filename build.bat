@echo off
g++ -std=c++14 -O2 -Wall -Wextra -o chess.exe src\main.cpp src\types.cpp src\board.cpp src\movegen.cpp src\perft.cpp src\evaluate.cpp src\search.cpp src\tt.cpp
if %errorlevel% neq 0 (
    echo Build esuat.
    exit /b %errorlevel%
)
echo Build reusit: chess.exe
