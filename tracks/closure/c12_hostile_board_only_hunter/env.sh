R=/Users/computer/checkmate-work
T=$R/tracks
S=$T/phase5/s02_k_pair
A=$T/phase3/a05_audit_board_only_wb
B=$T/phase3/a04_break_psi_vleg_wb
F=$T/fide_75_universal/p3_7axis_partA
py=$R/.venv/bin/python3
build(){ clang++ -std=c++20 -O3 -Wall -I"$S" -I"$F" "$1.cpp" -o "$1"; }
