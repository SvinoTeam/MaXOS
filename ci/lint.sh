#!/bin/bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

echo "==> Putting ci/.clang-tidy"
cat << 'EOF' > ci/.clang-tidy
# Clang-tidy file 
# Gen by linter.sh (!!do not edit!!)
# MaXOS, CC0

Checks: >
  #-*,
  bugprone-*,
  clang-analyzer-*,
  performance-*,
  readability-inconsistent-declaration-parameter-name,
  readability-non-const-parameter,
  -bugprone-easily-swappable-parameters,
  -bugprone-reserved-identifier,
  -clang-analyzer-security.insecureAPI.DeprecatedOrUnsafeBufferHandling,
  -clang-analyzer-security.insecureAPI.strcpy,
  -bugprone-signed-bitwise,
  -performance-no-int-to-ptr,
  -clang-analyzer-optin.performance.Padding,
  -clang-analyzer-optin.core.FixedAddressDereference,
  -bugprone-narrowing-conversions,
  -bugprone-implicit-widening-of-multiplication-result,
  -clang-analyzer-security.PointerSub,
  -clang-analyzer-deadcode.DeadStores,
  -bugprone-unhandled-code-paths,
  -bugprone-switch-missing-default-case,
  -bugprone-unchecked-string-to-number-conversion
EOF

echo "==> Generating ci/compile_commands.json"
make clean
bear --output ci/compile_commands.json -- make

echo "==> Running clang-tidy"
mkdir -p 'ci/done'
OUTPUT_FILE="ci/done/ci_$(date +%Y-%m-%d_%H-%M-%S).txt"
find kernel userspace -name '*.c' -print0 | xargs -0 clang-tidy --config-file=ci/.clang-tidy -p ci 2>&1 | tee "$OUTPUT_FILE" || true

echo "==> Done. Warnings saved to $OUTPUT_FILE"
WARN_COUNT=$(grep -cE 'warning:|error:' "$OUTPUT_FILE" || echo 0)
echo "==> Total warnings/errors: $WARN_COUNT"
