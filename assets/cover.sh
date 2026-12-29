#!/bin/bash
# Usage: bash assets/cover.sh PATH_TO_CHROME   Draws docs/cover.png from assets/cover.html.
set -eo pipefail; cd "$(dirname "$0")/.."; T=out/cover; mkdir -p "$T"
python - <<'P'
import re
s=open('shared/logo.blood',encoding='utf8').read()
n=re.search(r'const SHAPES[^=]*= \[(.*?)\]',s,re.S)[1]
h=open('assets/cover.html',encoding='utf8').read().replace('/*SHAPES*/',' '.join(n.split()))
open('out/cover/cover.html','w',encoding='utf8').write(h)
P
W="$PWD"; command -v cygpath >/dev/null && W="$(cygpath -m "$PWD")"
"$1" --headless=new --disable-gpu --no-first-run --hide-scrollbars --user-data-dir="$(mktemp -d)" --window-size=1280,640 --screenshot="$W/docs/cover.png" "file:///$W/$T/cover.html"
