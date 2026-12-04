"""Bring version.json in line with the files in this repository.

Run it after copying a new firmware, extension or app into the repo, then commit and push.
Every cLOVER reads version.json to decide whether to offer an update, so a push that does not
change a version here is never offered to anyone.

  python tools/publish.py          rewrite version.json from the files
  python tools/publish.py --check  only report; exit 1 if anything is missing or out of step
"""
import json, re, sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

def firmware():
    src = (ROOT / 'firmware/cLOVER/cLOVER.ino').read_text(encoding='utf-8')
    v = re.search(r'#define FW_VERSION "([0-9.]+)"', src).group(1)
    return v, f'firmware/cLOVER_v{v}.bin'

def extension():
    v = json.loads((ROOT / 'chrome/cLOVER extension/manifest.json').read_text(encoding='utf-8'))['version']
    return v, 'chrome/install-cLOVER-extension.cmd'

def app():
    apks = sorted(ROOT.glob('app/cLOVER-app-*.apk'), key=lambda p: [int(x) for x in re.findall(r'\d+', p.stem)])
    if not apks: return None, None
    return re.search(r'cLOVER-app-([0-9.]+)\.apk', apks[-1].name).group(1), 'app/' + apks[-1].name

def main():
    check = '--check' in sys.argv
    out = {'format': 1}; bad = []
    for key, fn in (('firmware', firmware), ('extension', extension), ('app', app)):
        v, f = fn()
        if not v: continue
        if not (ROOT / f).exists(): bad.append(f'{key} {v}: {f} is missing')
        out[key] = {'version': v, 'file': f}
    path = ROOT / 'version.json'
    old = json.loads(path.read_text(encoding='utf-8')) if path.exists() else {}
    for k in ('firmware', 'extension', 'app'):
        a, b = old.get(k, {}).get('version'), out.get(k, {}).get('version')
        print(f'{k:10} {a or "-":>8} -> {b or "-"}' + ('' if a == b else '   (will be offered)'))
    for m in bad: print('PROBLEM:', m)
    if check: sys.exit(1 if bad or old != out else 0)
    if bad: sys.exit(1)
    path.write_text(json.dumps(out, indent=2) + '\n', encoding='utf-8'); print('version.json written')

if __name__ == '__main__':
    main()
