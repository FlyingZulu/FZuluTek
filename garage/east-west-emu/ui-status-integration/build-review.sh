#!/bin/sh
set -eu
base=$(realpath "$1")
here=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
for side in east west; do
 dest="$here/.build/$side"
 mkdir -p "$dest/shots"
 for f in app.c app.h zulu_font.h zulu_logos.h zulu_controls.h words.tsv fm1.toml status_preview.h status_surface.h header_fixture.h zulu_vu_trace.c zulu_vu_trace.h; do cp "$here/$f" "$dest/$f"; done
 if [ "$side" = west ]; then
  sed -i '1i#define ZULU_WEST 1' "$dest/app.h"
  sed -i 's/EAST-UI-REVIEW/WEST-UI-REVIEW/;s/east UI REVIEW/west UI REVIEW/' "$dest/fm1.toml"
 fi
 python3 "$base/tools/build.py" "$dest" --host
 "$dest/build/host/$side-ui-review_host" "$here/review.txt" "$dest/shots" >"$dest/test.log"
 cat "$dest/test.log"
 if grep -q '^FAIL' "$dest/test.log"; then exit 1; fi
done
