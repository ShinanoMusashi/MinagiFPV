#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p Proof Preview
./Start.command -unattended -MinagiCheck -FullStdOutLogOutput
cp Saved/LastFlight.log Proof/verify.log
grep 'MINAGI ' Proof/verify.log > Proof/verification.txt
cat Proof/verification.txt
grep -q 'MINAGI QA checks=12 failed=0' Proof/verification.txt
if grep -qE 'Fatal error|Failed to compile Material|LogTemp: Error:' Proof/verify.log; then exit 1; fi
for p in 01-West 02-Door 03-Lake 04-East 05-Overlook 06-Line 07-Gate 08-Exit 09-Bank 10-Data 11-Help; do
    test -s "Preview/$p.png"
done
