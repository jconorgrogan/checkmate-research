#!/bin/bash
set -eu
W=$HOME/checkmate-work
S=$W/tracks/phase5/s03_kq_qk_and_castling_closure
clang++ -std=c++20 -O3 -UNDEBUG -I"$S" -I"$W/tracks/t20_cleanroom_qc" -Xpreprocessor -fopenmp -I/opt/homebrew/opt/libomp/include -L/opt/homebrew/opt/libomp/lib -lomp "$@"
