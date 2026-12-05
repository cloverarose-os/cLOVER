# Packs the browser extension (chrome/cLOVER extension) into the app as assets/ext, with the shims. Run before building the APK,
# every time the extension changes, so the app's Scene stays identical to the extension's.
import json, os, shutil, re
HERE = os.path.dirname(os.path.abspath(__file__)); S = os.path.dirname(HERE)
EXT = os.path.join(HERE, '..', '..', '..', 'chrome', 'cLOVER extension'); OUT = os.path.join(HERE, '..', 'app', 'src', 'main', 'assets', 'ext')
ORIGIN = 'http://appassets.androidplatform.net'
ver = json.load(open(os.path.join(EXT, 'manifest.json')))['version']
if os.path.isdir(OUT): shutil.rmtree(OUT)
os.makedirs(OUT)
for f in ['app.js', 'app.css', 'content.css', 'manifest.json']: shutil.copy(os.path.join(EXT, f), OUT)
shutil.copytree(os.path.join(EXT, 'icons'), os.path.join(OUT, 'icons'))
bg = open(os.path.join(EXT, 'background.js')).read()
open(os.path.join(OUT, 'background.js'), 'w').write('// the extension engine, unchanged, kept in its own scope inside the page\n(() => {\n' + bg + '\n})();\n')
open(os.path.join(OUT, 'shim.js'), 'w').write(open(os.path.join(S, 'scene', 'shim.js')).read().replace('__EXT_VERSION__', ver))
h = open(os.path.join(EXT, 'app.html')).read()
assert '<script src="app.js"></script>' in h
h = h.replace('<script src="app.js"></script>', '<script src="shim.js"></script>\n<script src="background.js"></script>\n<script src="app.js"></script>')
open(os.path.join(OUT, 'app.html'), 'w').write(h)
fr = open(os.path.join(S, 'scene', 'frame_shim.js')).read().replace('__EXT_ORIGIN__', ORIGIN).replace('__EXT_VERSION__', ver)
content = open(os.path.join(EXT, 'content.js')).read()
fr = fr.replace('/*__CONTENT_JS__*/', content)
open(os.path.join(OUT, 'frame.js'), 'w').write(fr)
print('scene assets for extension', ver, sorted(os.listdir(OUT)))
