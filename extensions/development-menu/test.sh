#!/bin/sh
set -eu
cd "$(dirname "$0")"
output=$(mktemp -d)
trap 'rm -rf "$output"' EXIT
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
    -I../../dashborne/extensions tests/test_extension.c diagnostics.c -fno-builtin -lz -o "$output/test"
"$output/test"
clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-builtin \
    -I../../dashborne/extensions tests/test_diagnostics.c -lz -o "$output/diagnostics"
"$output/diagnostics"
