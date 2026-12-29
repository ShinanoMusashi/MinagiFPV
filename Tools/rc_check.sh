#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof
"${CXX:-clang++}" -O2 -std=c++20 -Wall -Wextra -Werror ${RC_SANITIZE:-} Tools/rc_check.cpp -o Proof/radio_check
Proof/radio_check
