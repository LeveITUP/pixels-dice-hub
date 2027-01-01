#!/usr/bin/env bash
# Collect built firmware images into docs/manual/static/firmware/ and write
# esp-web-tools manifests so the manual's "Flash firmware" page can install
# them straight from the browser. Run after building the boards you want to
# publish; builds that are missing are skipped with a warning.
set -euo pipefail

root="$(cd -- "$(dirname -- "$0")/.." && pwd)"
out="$root/docs/manual/static/firmware"
version="$(git -C "$root" describe --tags --always --dirty 2>/dev/null || echo dev)"
built="$(date -u +%Y-%m-%dT%H:%M:%SZ)"

# id | build directory | esp-web-tools chipFamily | human name
boards=(
  "s3_amoled_164|$root/build-s3-amoled|ESP32-S3|Waveshare ESP32-S3-Touch-AMOLED-1.64"
  "c6_lcd_147|$root/build-c6|ESP32-C6|Waveshare ESP32-C6-Touch-LCD-1.47"
  "headless|$root/headless/build|ESP32|Headless ESP32 (web UI only)"
)

mkdir -p "$out"
index_entries=()

for spec in "${boards[@]}"; do
  IFS='|' read -r id build_dir chip name <<<"$spec"
  flash_args="$build_dir/flash_args"
  if [ ! -f "$flash_args" ]; then
    echo "skip $id: no build at $build_dir" >&2
    continue
  fi

  dest="$out/$id"
  rm -rf "$dest"
  mkdir -p "$dest"

  parts=()
  merge_args=()
  flash_opts=""
  while read -r offset path; do
    [ -z "$offset" ] && continue
    if [ "${offset#--}" != "$offset" ]; then
      flash_opts="$offset $path"
      continue
    fi
    cp "$build_dir/$path" "$dest/$(basename "$path")"
    parts+=("{\"path\": \"$(basename "$path")\", \"offset\": $((offset))}")
    merge_args+=("$offset" "$dest/$(basename "$path")")
  done <"$flash_args"

  # Single image for people flashing with esptool by hand.
  if command -v esptool >/dev/null 2>&1 || python -m esptool version >/dev/null 2>&1; then
    # shellcheck disable=SC2086
    python -m esptool --chip "$(echo "$chip" | tr 'A-Z' 'a-z' | tr -d '-')" \
      merge_bin -o "$dest/pixels-dice-hub-$id-merged.bin" $flash_opts \
      "${merge_args[@]}" >/dev/null
  else
    echo "warn $id: esptool not available; merged image not written" >&2
  fi

  parts_json="$(IFS=,; echo "${parts[*]}")"
  cat >"$dest/manifest.json" <<EOF
{
  "name": "Pixels Dice Hub ($name)",
  "version": "$version",
  "new_install_prompt_erase": true,
  "new_install_improv_wait_time": 0,
  "builds": [
    {
      "chipFamily": "$chip",
      "parts": [$parts_json]
    }
  ]
}
EOF
  index_entries+=("{\"id\": \"$id\", \"name\": \"$name\", \"chip\": \"$chip\", \"flash_options\": \"$flash_opts\"}")
  echo "packaged $id ($chip) -> firmware/$id/"
done

index_json="$(IFS=,; echo "${index_entries[*]}")"
cat >"$out/index.json" <<EOF
{"version": "$version", "built": "$built", "boards": [$index_json]}
EOF
echo "firmware version $version"
