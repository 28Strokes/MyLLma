#!/usr/bin/env bash
# 本地质量门禁：配置 + 编译 + 全量测试。
# 用法：
#   bash scripts/check.sh                    # 全量
#   bash scripts/check.sh --gtest_filter=...  # 只跑某组
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"

export LD_LIBRARY_PATH="$ROOT/lib:/usr/local/lib:${LD_LIBRARY_PATH:-}"
exec ./build/test/test_llm "$@"
