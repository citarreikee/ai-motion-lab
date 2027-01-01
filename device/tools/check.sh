#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
c++ -std=c++17 -O3 -fsanitize=undefined,bounds -fno-sanitize-recover=all tools/validate.cpp -o build/validate
build/validate
c++ -std=c++17 -O3 tools/preview.cpp -o build/preview
c++ -std=c++17 -O3 -DGLASS_REFERENCE tools/preview.cpp -o build/reference
cmp <(build/preview 48) <(build/reference 48)
echo "Visibility culling matches the unculled render."
c++ -std=c++17 -O2 -fsanitize=undefined,bounds -fno-sanitize-recover=all tools/gallery.cpp -o build/gallery
build/gallery >build/gallery.raw
