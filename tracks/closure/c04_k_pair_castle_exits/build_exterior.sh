#!/bin/sh
set -eu
cd "$(dirname "$0")"
S=${S2:-../../phase5/s02_k_pair}
c++ -std=c++20 -O3 -Wall -Wextra -UNDEBUG -I"$S" -I/opt/homebrew/opt/libomp/include solver.cpp -o exterior_solver
