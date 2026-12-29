#!/bin/bash
# Usage: bash demo/build.sh   Builds the self-playing window with made-up data (Windows).
set -eo pipefail; cd "$(dirname "$0")/.."; S=out/demo; mkdir -p "$S/dist"; rm -f "${S:?}"/*.blood
cp shared/*.blood windows/*.blood windows/package.lock assets/icon.ico demo/demo.blood "$S/"; cd "$S"; rm -f ./*_tests.blood
# The real main gives way to the player, and the window learns to draw a pointer.
python - <<'P'
s=open('app.blood',encoding='utf8').read()
s=s[:s.index('pub fn main() -> u8 {')]
for a,b in [('    pub self_mem: Option<u64> = .None\n','    pub self_mem: Option<u64> = .None\n    pub playing: bool = false\n    pub px: f32 = 0.0\n    pub py: f32 = 0.0\n    pub press: bool = false\n    pub pressed: u64 = 0\n'),
 ('        if s.dialog.ask != .Nothing { dialog(s, mut v, mut n, g) }\n','        if s.dialog.ask != .Nothing { dialog(s, mut v, mut n, g) }\n        pointer(s, mut v, g)\n')]:
    assert s.count(a)==1; s=s.replace(a,b)
open('app.blood','w',encoding='utf8',newline='\n').write(s)
P
blood check; blood build bloodtrail.app.main --release -o dist/BloodTrailDemo.exe
