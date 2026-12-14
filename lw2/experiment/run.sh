#!/usr/bin/env bash
# Запуск эксперимента с macOS: собирает Linux-образ и выполняет bench.sh в контейнере.
# Путь к картинке — относительно папки lw2 (она монтируется в контейнер)
set -euo pipefail

cd "$(dirname "$0")/.."

INPUT=${1:-experiment/in.bmp}
RADIUS=${2:-15}

docker build -t blur-experiment experiment
docker run --rm -v "$PWD":/work blur-experiment bash experiment/bench.sh "$INPUT" "$RADIUS"
