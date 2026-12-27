#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Checks of Boink. These are PC checks, not evidence of speed or installability on an IHU."""
import os
import re
import shutil
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from PySide6.QtGui import QImage

KIT = Path(os.environ.get('KIT') or Path(__file__).resolve().parents[1] / 'kit')
sys.path.insert(0, str(KIT / 'sim'))
from ihu_app import App  # noqa: E402
import ihu_app  # noqa: E402
import ihu_logs  # noqa: E402
import ihu_loop  # noqa: E402
import ihu_trouble  # noqa: E402

# The shared simulator intentionally lacks glGetVertexAttribPointerv. Use the
# adapter in tools/ for every shared check.
LOCAL_SIM = Path(__file__).resolve().parents[1] / 'tools/ihu-tile-sim.py'
ihu_app.SIM = LOCAL_SIM
for module in (ihu_logs, ihu_loop, ihu_trouble):
    module.SIM = LOCAL_SIM.parents[1] / 'tests/quick-sim.py'

MESH = (Path(__file__).resolve().parents[1] / 'host/mesh.h').read_text()
TRIANGLES = int(re.search(r'BOINK_TRIANGLE_COUNT (\d+)', MESH)[1])

app = App(sys.argv[1], sys.argv[2], sys.argv[3:])


def native():
    shot = app.out / 'native.png'
    log, bad, _ = app.unit(
        'native',
        f'--unit 3.0 --cpu a9 --state 0.3,3 --state 1.2,4 --shot 2.2,{shot} --exit-after 3.2')
    for text in ('[unit] IHU 3.0', f'[boink] start: {TRIANGLES} triangles', f'[boink] first draw: {TRIANGLES} triangles',
                 '[boink] GL vendor:', '[boink] GL renderer:', '[boink] GL version:',
                 '[boink] GL extensions', '[boink] GL samples ', '[boink] ES 3 vertex-array',
                 '[boink] viewport 8,575 748 x 233', '[boink] viewport 10,148 748 x 660',
                 'OpenGL error 0', '[boink] fps '):
        if text not in log:
            bad.append(f'no {text!r} in the native log')
    if '[boink] ES 3 vertex-array path ready' in log and '[boink] ES 3 vertex-array draw and restore, OpenGL error 0' not in log:
        bad.append('the validated ES 3 vertex array did not draw and restore successfully')
    if '[boink] ES 3 vertex-array path ready' in log:
        for size in ('748 x 233', '748 x 660'):
            if f'[boink] framebuffer with 4 samples, {size}: status 8cd5' not in log:
                bad.append(f'no complete multisampled framebuffer of {size}')
        if '[boink] smooth edges copied to the window, OpenGL error 0' not in log:
            bad.append('the smooth edges did not reach the window')
    if not shot.is_file() or shot.stat().st_size < 1000:
        bad.append('the native simulator did not write a picture')
    return bad


def springs():
    """The physics alone, on the PC: it comes to rest, each pushes the other, no chatter, and a wild finger does not blow it up."""
    here = Path(__file__).resolve().parent
    exe = app.out / 'springs'
    cc = shutil.which('clang') or shutil.which('cc')
    done = subprocess.run([cc, '-O1', '-Wall', '-Werror', str(here / 'springs.c'), '-lm', '-o', str(exe)], capture_output=True, text=True)
    if done.returncode: return [done.stderr]
    done = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
    return done.stdout.splitlines() + ['the program failed'] * bool(done.returncode)


def boink():
    """One at the start; then each dragged into the other gives one more, and the page hears the number."""
    log, bad, _ = app.unit(
        'boink', '--state 0.3,4 --drag 4,250,450,640,450 --drag 8,520,450,130,450 --exit-after 10')
    order = [log.find(x) for x in ('[boink] boink 1,', '[boink] press 250,450: left', '[boink] press 520,450: right')]
    if -1 in order or order != sorted(order): return bad + [f'the start and the two presses are not in the log, in order: {order}']
    if '[boink] boink ' not in log[order[1]:order[2]]: bad.append('the left one dragged into the right one does not boink')
    if '[boink] boink ' not in log[order[2]:]: bad.append('the right one dragged into the left one does not boink')
    if 'main.qml gets boinks 1' not in log: bad.append('the page does not hear of it')
    return bad


def touch():
    log, bad, _ = app.unit(
        'touch', '--state 0.3,3 --drag 1,320,690,480,710 --exit-after 3')
    for text in ('[boink] press 320,690: left', '[boink] release deformation'):
        if text not in log:
            bad.append(f'no {text!r} in the touch log')
    return bad


def looks():
    """Every finish compiles and draws, and after the last comes the first."""
    names = ('satin', 'soap', 'metal', 'stress')
    shots = [app.out / f'look-{n}.png' for n in names]
    log, bad, _ = app.unit(
        'looks', '--state 0.3,4 ' + ' '.join(f'--shot {1.2 + i},{s} --signal {1.5 + i},nextLook' for i, s in enumerate(shots)) +
        ' --signal 5,touched,1,169,593 --signal 5.2,touched,2,650,770'
        f' --shot 6.5,{app.out / "strap.png"} --exit-after 7')
    for i in (1, 2, 3, 0):
        if f'[boink] look {i}\n' not in log:
            bad.append(f'look {i} was not reached')
    if 'does not compile' in log or 'does not link' in log or 'does not work here' in log:
        bad.append('a look has no program')
    pictures = [s.read_bytes() if s.is_file() else b'' for s in shots]
    if not all(pictures) or len(set(pictures)) != len(names):
        bad.append('the looks do not give four different pictures')
    return bad


def refused():
    """A look whose program does not link is left out, for good, and the ones after it are still reached."""
    log, bad, _ = app.unit(
        'refused', '--refuse-look 1 --state 0.3,4 ' + ' '.join(f'--signal {1.5 + i},nextLook' for i in range(4)) + ' --exit-after 8')
    want = ['[boink] look 1\n', '[boink] the program does not link', '[boink] look 1 does not work here', '[boink] look 3\n', '[boink] look 0\n', '[boink] look 2\n']
    at = -1
    for text in want:                          # 1 is refused and 2 comes instead; then 3, 0, and 2 again without a try of 1
        at = log.find(text, at + 1)
        if at < 0: bad.append(f'no {text.strip()!r} in the log, in this order: {[w.strip() for w in want]}'); break
    if log.count('[boink] look 1\n') != 1 or log.count('does not link') != 1: bad.append('the refused look was tried again')
    if 'main.qml gets look 2' not in log: bad.append('the page does not hear which look came instead')
    return bad


def steps():
    """A slow graphics chip: only as much is left out as helps, and nothing if nothing helps."""
    runs = {
        'smooth': ('--slow-smooth 60 --exit-after 8',
                   ['quality 0, look 0, 748 x 660: one frame takes', 'full screen goes from quality 0 to 1',
                    'quality 1, look 0, 748 x 660: one frame takes'], ['to 2', 'to 3']),
        'all': ('--slow-gpu 250 --exit-after 18',
                ['from quality 0 to 1', 'from quality 1 to 2', 'from quality 2 to 3',
                 'framebuffer with 1 samples, 498 x 440: status 8cd5', 'back to full quality',
                 'framebuffer with 4 samples, 748 x 660: status 8cd5'], []),
        'es2': ('--no-es3 --slow-gpu 250 --exit-after 11', ['from quality 0 to 2', 'back to full quality'], ['to 1', 'to 3']),
    }
    with ThreadPoolExecutor(3) as pool:
        waiting = [pool.submit(app.scene, f'steps-{n}', '--state 0.3,4 ' + args, want, never) for n, (args, want, never) in runs.items()]
        # with the PC's software renderer even fewer things to draw are too many
        soft = lambda n: 'llvmpipe' in (app.out / f'steps-{n}/log.txt').read_text()
        return [f'{n}: {b}' for n, w in zip(runs, waiting) for b in w.result()
                if not (n == 'smooth' and 'is in the log' in b and soft(n))]


def fallback():
    log, bad, _ = app.unit(
        'fallback', '--without libglesv2.dll --state 0.3,3 --exit-after 2')
    for text in ('[boink] libGLESv2.dll: error', 'GLES 2 unavailable; static fallback'):
        if text not in log:
            bad.append(f'no {text!r} in the no-GLES log')
    if '[boink] fps ' in log:
        bad.append('fps is reported although no native renderer drew')
    return bad


def es2_fallback():
    log, bad, _ = app.unit(
        'es2-fallback', '--no-es3 --state 0.3,3 --exit-after 2')
    for text in (f'[boink] first draw: {TRIANGLES} triangles',
                 '[boink] ES 3 vertex-array path unavailable; using ES 2 restore'):
        if text not in log:
            bad.append(f'no {text!r} in the ES 2 fallback log')
    if '[boink] framebuffer with 4 samples' in log:
        bad.append('the ES 2 fallback used the hidden multisampled framebuffer')
    if '[boink] ES 3 vertex-array draw and restore' in log:
        bad.append('the ES 2 fallback used the hidden ES 3 vertex array')
    return bad


def page():
    p = app.page()
    if p.bad:
        return p.result()
    p.hear('touched')
    p.expect('no triangles without the program', p.get('triangles'), 0)
    p.expect('the PC page starts with the fallback', p.find('fallback').property('visible'), True)
    p.expect('the tile, where the pair is drawn', (p.get('areaX'), p.get('areaY'), p.get('areaWidth'), p.get('areaHeight')),
             (8, 575, 748, 233))
    im = p.shot('tile')
    p.outside(im, (4, 600), (300, 315), (300, 900))
    p.expect('inside the tile', im.pixelColor(12, 890).name(), '#311f2b')

    p.tap('fullScreen')
    p.expect('full screen is asked for', [x for x in p.told if x[0] == 'wantsFullScreen'], [('wantsFullScreen',)])

    # A real drag through the QML MouseArea, in absolute screen coordinates.
    from PySide6.QtCore import QPoint, Qt
    from PySide6.QtTest import QTest
    area = p.find('boinkTouch')
    if not area:
        p.bad.append('nothing is named boinkTouch')
    else:
        centre = area.mapToScene(area.boundingRect().center())
        start = QPoint(int(centre.x()), int(centre.y()))
        end = QPoint(start.x() + 45, start.y() + 25)
        QTest.mousePress(p.view, Qt.LeftButton, Qt.NoModifier, start)
        QTest.mouseMove(p.view, end)
        QTest.mouseRelease(p.view, Qt.LeftButton, Qt.NoModifier, end)
        p.app.processEvents()
    touches = [x for x in p.told if x[0] == 'touched']
    if not touches or touches[0][1] != 1 or touches[-1][1] != 0 or not any(x[1] == 2 for x in touches):
        p.bad.append(f'the drag did not produce press, move and release: {touches}')
    for item in touches:
        if len(item) != 4 or not (8 <= item[2] <= 756 and 575 <= item[3] <= 808):
            p.bad.append(f'touch coordinates are not absolute tile coordinates: {item}')

    if area:                                   # the unit takes the finger away: the page lets go
        before = len(touches)
        QTest.mousePress(p.view, Qt.LeftButton, Qt.NoModifier, start)
        area.canceled.emit()
        p.app.processEvents()
        after = [x for x in p.told if x[0] == 'touched'][before:]
        if not after or after[-1][1] != 0: p.bad.append(f'a cancelled touch does not let go: {after}')
        QTest.mouseRelease(p.view, Qt.LeftButton, Qt.NoModifier, start)

    p.hear('nextLook')
    p.set('nativeReady', 1)
    p.tap('nextLook')
    p.expect('the next look is asked for', [x for x in p.told if x[0] == 'nextLook'], [('nextLook',)])
    p.expect('native readiness hides the fallback', p.find('fallback').property('visible'), False)
    p.set('nativeReady', 0)
    p.set('triangles', 256)
    p.set('fps', 42)
    p.expect('host properties reach the page', (p.get('triangles'), p.get('fps')), (256, 42))
    p.set('status', 'Drag one')
    p.expect('what to do', p.find('status').property('text'), 'Drag one')
    p.set('boinks', 3)
    p.expect('the boinks are counted', p.find('status').property('text'), 'Boinks: 3')
    p.place(10, 56, 748, 856, 1)
    p.expect('full screen, where the pair is drawn', (p.get('areaX'), p.get('areaY'), p.get('areaWidth'), p.get('areaHeight')),
             (10, 148, 748, 660))
    im = p.shot('full')
    p.outside(im, (4, 600), (300, 20), (300, 950))
    return p.result()


results = app.together({'springs': springs, 'native': native, 'boink': boink, 'touch': touch, 'looks': looks, 'refused': refused, 'steps': steps, 'fallback': fallback, 'es2-fallback': es2_fallback})
if 'looks' in results:
    # After cycling back to Studio, pull down and inward. The old shader
    # left a skin-coloured gap between the strap and panel near row 430.
    pull = QImage(str(app.out / 'strap.png'))
    if pull.isNull():
        results['looks'].append('missing strap screenshot')
    else:
        for y in range(345, 465):
            if not any(pull.pixelColor(x, y).green() < 70 for x in range(130, 310)):
                results['looks'].append(f'detached strap at row {y}')
                break
    # Different backgrounds alone used to hide a black mesh. Sample both satin panels.
    satin = QImage(str(app.out / 'look-satin.png'))
    for x in (245, 523):
        if satin.isNull() or satin.pixelColor(x, 478).red() < 145:
            results['looks'].append(f'no lit satin at x={x}')
results.update(app.usual())
if not app.only or 'page' in app.only:
    results['page'] = page()       # last: Qt wants the first thread
app.report(results)
