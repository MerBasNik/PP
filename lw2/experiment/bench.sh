#!/usr/bin/env bash
# Запускается внутри Linux-контейнера из папки lw2: собирает blur и замеряет время
# для N = 1..16 потоков на 1..4 ядрах, по 5 замеров на точку, затем строит графики
set -euo pipefail

INPUT=${1:?"Использование: bench.sh <input.bmp> [radius]"}
RADIUS=${2:-15}
MAX_CORES=4
MAX_THREADS=16
REPEATS=5
OUT_DIR=experiment/results
BLUR="$OUT_DIR/blur"
CSV="$OUT_DIR/results.csv"

mkdir -p "$OUT_DIR"

available=$(nproc)
if ((available < MAX_CORES)); then
	echo "В контейнере доступно $available CPU, нужно $MAX_CORES." \
		"Увеличь CPU в Docker Desktop → Settings → Resources." >&2
	exit 1
fi

# Корневой CMakeLists.txt требует CMake 4.1, которого нет в Ubuntu,
# поэтому собираем напрямую с теми же флагами, что CMake даёт в Release: -O3 -DNDEBUG
echo "Сборка..." >&2
g++ -std=c++20 -O3 -DNDEBUG -pthread -isystem third_party/stb ./*.cpp -o "$BLUR"

# Пункт 7 задания: результат не зависит от числа потоков
"$BLUR" "$INPUT" "$OUT_DIR/out1.bmp" 1 "$RADIUS" >/dev/null
"$BLUR" "$INPUT" "$OUT_DIR/out16.bmp" 16 "$RADIUS" >/dev/null
if ! cmp "$OUT_DIR/out1.bmp" "$OUT_DIR/out16.bmp"; then
	echo "out1.bmp и out16.bmp различаются — замерять нет смысла" >&2
	exit 1
fi
echo "cmp out1.bmp out16.bmp: файлы совпадают" >&2

# hardware_concurrency не учитывает taskset, поэтому число ядер пишем отдельной колонкой
echo "cores,threads,radius,hardware_concurrency,ms" >"$CSV"
for ((cores = 1; cores <= MAX_CORES; ++cores)); do
	for ((threads = 1; threads <= MAX_THREADS; ++threads)); do
		for ((rep = 1; rep <= REPEATS; ++rep)); do
			line=$(taskset -c "0-$((cores - 1))" "$BLUR" "$INPUT" "$OUT_DIR/out.bmp" "$threads" "$RADIUS")
			echo "$cores,$line" >>"$CSV"
			echo "ядер $cores, потоков $threads, замер $rep: $line" >&2
		done
	done
done

python3 experiment/plot.py "$CSV" "$OUT_DIR"
