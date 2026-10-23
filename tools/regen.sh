#!/usr/bin/env bash
# Vuelve a recompilar SLES_507.53 con recomp/config.toml y copia al runtime solo los .cpp/.h que cambiaron
# (evita recompilar todo el runtime). Uso: tools/regen.sh  (después de build.sh)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
W="$ROOT/work"
REC="$W/recomp"
cp "$ROOT/recomp/config.toml" "$ROOT/recomp/funcmap.csv" "$REC/"
sed -i 's#^output = .*#output = "./output.new/"#' "$REC/config.toml"
rm -rf "$REC/output.new" && mkdir -p "$REC/output.new"
(cd "$REC" && "$W/PS2Recomp/build-tools/ps2xRecomp/ps2_recomp" config.toml > recomp.log 2>&1)
echo "Errores de recompilación: $(grep -c '\[error\]' "$REC/recomp.log" || true)"
RUNNER="$W/PS2Recomp/ps2xRuntime/src/runner"
INC="$W/PS2Recomp/ps2xRuntime/include"
n=0
for f in "$REC"/output.new/*.cpp; do b=$(basename "$f"); cmp -s "$f" "$RUNNER/$b" || { cp "$f" "$RUNNER/$b"; n=$((n+1)); }; done
for f in "$REC"/output.new/*.h; do b=$(basename "$f"); cmp -s "$f" "$INC/$b" || { cp "$f" "$INC/$b"; n=$((n+1)); }; done
# Archivos generados que ya no existen
for f in "$RUNNER"/sub_*.cpp "$RUNNER"/entry_*.cpp; do [ -e "$REC/output.new/$(basename "$f")" ] || { rm -f "$f"; n=$((n+1)); }; done
echo "Archivos actualizados: $n"
