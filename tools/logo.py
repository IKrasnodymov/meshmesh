#!/usr/bin/env python3
"""The MeshMesh logo: one drawing, written into every place that shows it.

  python tools/logo.py            write the files (site, app, board page, boot screen)
  python tools/logo.py --check    fail if one of them differs from the drawing (CI)
  python tools/logo.py --og       also redraw site/img/og.png (needs playwright)

The mark is a chat bubble with the letter M cut out of it, a single path in a 64x64 box
(fill-rule evenodd), so it works in one colour: notification icon, themed launcher icon, print.
"""
import argparse, base64, math, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
BUBBLE = 'M18 11H46A9 9 0 0 1 55 20V36A9 9 0 0 1 46 45H30L18 55V45A9 9 0 0 1 9 36V20A9 9 0 0 1 18 11Z'
# A 5-unit stroke of M 20,36 20,21 32,32 44,21 44,36 with round ends, as an outline.
LETTER = ('M17.5 36A2.5 2.5 0 0 0 22.5 36V26.68L30.31 33.84A2.5 2.5 0 0 0 33.69 33.84L41.5 26.68V36'
          'A2.5 2.5 0 0 0 46.5 36V21A2.5 2.5 0 0 0 42.31 19.16L32 28.61L21.69 19.16A2.5 2.5 0 0 0 17.5 21Z')
MARK = BUBBLE + LETTER
ACCENT, TOP, BOTTOM = '#1fc2ae', '#10302d', '#0a1518'
XML = '<?xml version="1.0" encoding="utf-8"?>\n<!-- Written by tools/logo.py -->\n'


def svg(body, box='0 0 64 64'):
    return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{box}">{body}</svg>'


def path(fill=ACCENT, extra=''):
    return f'<path fill="{fill}" fill-rule="evenodd"{extra} d="{MARK}"/>'


def icon():
    return svg(f'<defs><linearGradient id="g" x2="0" y2="1"><stop stop-color="{TOP}"/><stop offset="1" stop-color="{BOTTOM}"/></linearGradient></defs>'
               f'<rect width="64" height="64" rx="15" fill="url(#g)"/>' + path(extra=' transform="translate(1.6 .65) scale(.95)"'))


def vector(size, scale, color):
    # The mark's box is 9..55 by 11..55: its middle (32, 33) goes to the middle of the icon.
    x, y = round(size/2-32*scale, 3), round(size/2-33*scale, 3)
    return (XML + '<vector xmlns:android="http://schemas.android.com/apk/res/android"\n'
            f'    android:width="{size}dp" android:height="{size}dp" android:viewportWidth="{size}" android:viewportHeight="{size}">\n'
            f'    <group android:scaleX="{scale}" android:scaleY="{scale}" android:translateX="{x}" android:translateY="{y}">\n'
            f'        <path android:fillType="evenOdd" android:fillColor="{color.upper()}"\n            android:pathData="{MARK}" />\n'
            '    </group>\n</vector>\n')


def outline(d):
    """The path as polygons: the commands used above, arcs of a circle in 16 steps."""
    shapes, x, y = [], 0, 0
    for command, args in re.findall(r'([MLHVAZ])([^MLHVAZ]*)', d):
        v = [float(n) for n in args.split()]
        if command == 'Z':
            continue
        if command == 'M':
            shapes.append([])
        x0, y0 = x, y
        x, y = {'H': lambda: (v[0], y), 'V': lambda: (x, v[0])}.get(command, lambda: tuple(v[-2:]))()
        if command == 'A':
            r, turn = v[0], 1 if v[4] else -1
            dx, dy = (x-x0)/2, (y-y0)/2
            k = math.sqrt(max(0, r*r/(dx*dx+dy*dy)-1))*turn
            cx, cy = x0+dx-dy*k, y0+dy+dx*k
            a = math.atan2(y0-cy, x0-cx)
            sweep = (math.atan2(y-cy, x-cx)-a)*turn % (2*math.pi)*turn
            shapes[-1] += [(cx+r*math.cos(a+sweep*i/16), cy+r*math.sin(a+sweep*i/16)) for i in range(1, 16)]
        shapes[-1].append((x, y))
    return shapes


def bitmap(height):
    """The mark as rows of bits for Adafruit_GFX::drawBitmap: a pixel is lit when half of it is inside."""
    scale, shapes = 44/height, outline(MARK)
    width = round(46/scale)

    def inside(px, py):
        odd = False
        for s in shapes:
            for (x1, y1), (x2, y2) in zip(s, s[1:]+s[:1]):
                if (y1 > py) != (y2 > py) and px < x1+(py-y1)*(x2-x1)/(y2-y1):
                    odd = not odd
        return odd
    data = []
    for y in range(height):
        bits = [sum(inside(9+46*(x+(i+.5)/4)/width, 11+scale*(y+(j+.5)/4)) for i in range(4) for j in range(4)) >= 8 for x in range(width)]
        bits += [False]*(-width % 8)
        data += [sum(128 >> k for k in range(8) if bits[i+k]) for i in range(0, len(bits), 8)]
    return width, data


# The boot screen (include/Splash.h): the mark's height on each kind of display.
SCREENS = (('!defined(MM_COMPACT)', 105, '320x240'), ('defined(MM_HIRES)', 75, '240x135'),
           ('defined(MM_MIDRES)', 48, '160x80'), ('', 40, '128x64, and e-ink through it'))


def header():
    out = ['#pragma once', '// Written by tools/logo.py: the logo for the boot screen (Splash.h), one size for each kind of display.',
           '#include <Arduino.h>', '#include "Board.h"', 'namespace logo {']
    for i, (condition, height, screen) in enumerate(SCREENS):
        width, data = bitmap(height)
        out.append((f'#{"elif" if i else "if"} {condition}' if condition else '#else') + f' // {screen}')
        out.append(f'constexpr int Width={width},Height={height};\nconst uint8_t bits[] PROGMEM={{')
        out += [','.join(map(str, data[k:k+32])) + (',' if k+32 < len(data) else '};') for k in range(0, len(data), 32)]
    return '\n'.join(out + ['#endif', '}', ''])


def files():
    yield ROOT/'include/Logo.h', header()
    res = ROOT/'android/app/src/main/res/drawable'
    yield ROOT/'site/img/logo.svg', svg(path(), '8 9 48 48') + '\n'
    yield ROOT/'site/img/icon.svg', icon() + '\n'
    yield res/'ic_launcher_foreground.xml', vector(108, .95, ACCENT)
    yield res/'ic_launcher_background.xml', (XML + '<shape xmlns:android="http://schemas.android.com/apk/res/android">\n'
        f'    <gradient android:angle="270" android:startColor="{TOP.upper()}" android:endColor="{BOTTOM.upper()}" />\n</shape>\n')
    yield res/'ic_stat.xml', vector(24, .46, '#ffffff')
    page = (ROOT/'web/index.html').read_text(encoding='utf-8')
    tab = 'data:image/svg+xml;base64,' + base64.b64encode(icon().encode()).decode()
    page, a = re.subn(r'<link rel="icon" [^>]*>', f'<link rel="icon" href="{tab}">', page)
    page, b = re.subn(r'<symbol id="i-logo".*?</symbol>', f'<symbol id="i-logo" viewBox="8 9 48 48">{path("currentColor")}</symbol>', page)
    if (a, b) != (1, 1):
        sys.exit('web/index.html: the icon link or the i-logo symbol is missing')
    yield ROOT/'web/index.html', page


def og():
    from playwright.sync_api import sync_playwright
    shot = base64.b64encode((ROOT/'site/img/m9-home-ru.png').read_bytes()).decode()
    html = f'''<meta charset="utf-8"><style>*{{box-sizing:border-box}}body{{margin:0;width:1200px;height:630px;position:relative;overflow:hidden;font-family:Inter,Arial,sans-serif;color:#e4e9ee;
background:radial-gradient(circle at 890px 250px,#0f2c31,#080c11 420px) #080c11}}.l{{position:absolute;left:70px;top:76px}}.l svg{{width:124px;display:block}}h1{{font-size:88px;letter-spacing:-.03em;line-height:1;margin:26px 0 22px}}
p{{font-size:33px;line-height:1.38;margin:0}}.k{{color:#8d99a6;margin-top:24px}}.d{{position:absolute;right:10px;top:95px;padding:20px;border-radius:36px;background:#1a222b;border:2px solid #2a3542}}.d img{{display:block;width:560px;height:420px;image-rendering:pixelated}}</style>
<div class="l">{svg(path(), "8 9 48 48")}<h1>MeshMesh</h1><p>Связь без интернета<br>и сотовой сети</p><p class="k">Чаты · карты · радар</p></div><div class="d"><img src="data:image/png;base64,{shot}"></div>'''
    with sync_playwright() as p:
        browser = p.chromium.launch()
        page = browser.new_page(viewport={'width': 1200, 'height': 630})
        page.set_content(html)
        page.screenshot(path=str(ROOT/'site/img/og.png'))
        browser.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--og', action='store_true')
    args = parser.parse_args()
    stale = [(f, text) for f, text in files() if not f.exists() or f.read_text(encoding='utf-8') != text]
    if args.check:
        for f, _ in stale:
            print('differs from tools/logo.py:', f.relative_to(ROOT))
        if stale:
            sys.exit(1)
        print('logo: every place shows the same drawing')
        return
    for f, text in stale:
        f.write_text(text, encoding='utf-8')
        print('written', f.relative_to(ROOT))
    if args.og:
        og()


if __name__ == '__main__':
    main()
