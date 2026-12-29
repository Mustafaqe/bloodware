#!/usr/bin/env bash
# Build the pinned, freestanding Tree-sitter grammar with the same LLVM tools as Blood.
set -euo pipefail
cd "$(dirname "$0")/.."
dest="${XDG_DATA_HOME:-$HOME/.local/share}/zed/extensions/installed/blood"
if [[ -e "$dest" || -L "$dest" ]]; then
  echo "Keeping existing Zed extension at $dest"
  exit 0
fi
grammar=.build/tree-sitter-blood
rev=53868306130cb4039580b2d12bf9d57684f93ab8
mkdir -p .build
if [[ ! -d "$grammar" ]]; then
  git clone -q https://github.com/anomalyco/tree-sitter-blood.git "$grammar"
  git -C "$grammar" checkout -q "$rev"
fi
[[ "$(git -C "$grammar" rev-parse HEAD)" == "$rev" ]]
git -C "$grammar" diff --exit-code HEAD -- src
stage=$(mktemp -d .build/zed-XXXXXXXX)
cp -R editors/zed "$stage/blood"
mkdir "$stage/blood/grammars"
# This parser only uses NULL from stdlib.h. No WASI libc is needed.
echo '#include <stddef.h>' > "$stage/stdlib.h"
out="$stage/blood/grammars/blood.wasm"
clang --target=wasm32 -ffreestanding -nostdlib -fPIC -O2 -I"$stage" -I"$grammar/src" \
  "$grammar/src/parser.c" "$grammar/src/scanner.c" -Wl,--shared,--no-entry,--export=tree_sitter_blood \
  -Wl,--import-memory,--import-table,--allow-undefined -o "$out"
node - "$out" <<'JS'
const moduleWasm = new WebAssembly.Module(require('fs').readFileSync(process.argv[2]));
const env = {
  memory: new WebAssembly.Memory({ initial: 256 }),
  __indirect_function_table: new WebAssembly.Table({ initial: 16, element: 'anyfunc' }),
  __stack_pointer: new WebAssembly.Global({ value: 'i32', mutable: true }, 16000000),
  __memory_base: 65536, __table_base: 1,
};
const { exports: parser } = new WebAssembly.Instance(moduleWasm, { env });
parser.__wasm_apply_data_relocs();
const language = parser.tree_sitter_blood();
if (new DataView(env.memory.buffer).getUint32(language, true) !== 15) throw Error('Unexpected grammar ABI');
JS
sed -i '/^schema_version/a languages = ["languages/blood"]' "$stage/blood/extension.toml"
cp "$grammar/LICENSE" "$stage/blood/grammars/LICENSE"
mkdir -p "$(dirname "$dest")"
mv -Tn "$stage/blood" "$dest"
echo "Installed Blood grammar in $dest. Restart Zed to load it."
