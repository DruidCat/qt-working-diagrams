"""Генерация logos/ru-mentor-black-and-white.svg и .jpg.

Структура и размеры 1:1 взяты из images/ts-rus-black-and-white-1.svg:
внешняя чёрная рамка, белое поле, чёрный квадрат 77.5x77.5 сверху, слово
снизу. Вместо кривой и «ТМК» в квадрате — белая шишка (иконки
icons/src/dc.Mentor.cone.svg), вместо «ТехСервис» — «Ментор». Шрифт
Liberation Sans, буквы переведены в кривые (как в оригинале, без <text>),
капитель 11.61 и базовая линия y=103.79 как у исходной надписи.

JPG — рендер SVG cairosvg при 10x, белый фон, качество 95.
Запуск из корня репозитория: python3 tools/build_ru_mentor_logo.py
"""
import os
import re
import tempfile

import cairosvg
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from PIL import Image

SRC_LAYOUT = 'images/ts-rus-black-and-white-1.svg'
SRC_CONE = 'icons/src/dc.Mentor.cone.svg'
FONT = '/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf'
WORD = 'Ментор'

# Варианты палитры: ч/б и цвет (цвета рамки/квадрата/акцента из
# ts-rus-color.svg: подложка #d3d4d3, квадрат #040f11, акцент #ee732c).
VARIANTS = {
    'ru-mentor-black-and-white': dict(BACKDROP='#060e10', PAPER='#fff',
                                      SQUARE_C='#060e10', CONE_C='#fff',
                                      WORD_C='#060e10'),
    'ru-mentor-color': dict(BACKDROP='#d3d4d3', PAPER='#fff',
                            SQUARE_C='#040f11', CONE_C='#ee732c',
                            WORD_C='#ee732c'),
}

# геометрия исходника
VB_W, VB_H = 88.34, 119.11
SQUARE = (5.42, 5.42, 77.5, 77.5)   # x, y, w, h
WORD_W = 77.5                       # ширина слова как у «ТехСервис»
BASELINE_Y = 103.79                 # базовая линия надписи исходника
CONE_FRAC = 0.70                    # высота шишки от стороны квадрата


def text_to_paths(word, word_w, x_center, baseline_y):
    """Слово в SVG-path'ы (кривые шрифта), вписано в word_w по центру."""
    from fontTools.pens.transformPen import TransformPen
    font = TTFont(FONT)
    cmap = font.getBestCmap()
    glyphset = font.getGlyphSet()
    hmtx = font['hmtx'].metrics

    total = sum(hmtx[cmap[ord(ch)]][0] for ch in word)
    k = word_w / total
    x = x_center - word_w / 2.0
    out = []
    for ch in word:
        name = cmap[ord(ch)]
        pen = SVGPathPen(glyphset)
        # шрифт->SVG: масштаб k, инверсия Y, сдвиг; сам fontTools
        tpen = TransformPen(pen, (k, 0, 0, -k, x, baseline_y))
        glyphset[name].draw(tpen)
        d = (pen.get_commands() if hasattr(pen, 'get_commands')
             else pen.getCommands())
        if d:
            out.append(f'  <path d="{d}"/>')
        x += hmtx[name][0] * k
    return '\n'.join(out)


def cone_paths():
    """Пути шишки из SVG иконки (заливку задаёт группа)."""
    src = open(SRC_CONE, encoding='utf-8').read()
    body = re.search(r'<g fill-rule="evenodd">(.*?)</g>', src, re.S).group(1)
    body = re.sub(r'\s*fill="#[0-9A-Fa-f]+"', '', body)
    vb = re.search(r'viewBox="0 0 (\d+) (\d+)"', src)
    return body.strip(), int(vb.group(1)), int(vb.group(2))


def main():
    cone_body, cw, ch = cone_paths()
    sx, sy, sw, sh = SQUARE
    for name, col in VARIANTS.items():
        out_svg = f'images/{name}.svg'
        out_jpg = f'images/{name}.jpg'
        cone_h = CONE_FRAC * sh
        cone_w = cone_h * cw / ch
        tx = sx + (sw - cone_w) / 2.0
        ty = sy + (sh - cone_h) / 2.0
        scale = cone_h / ch
        cone_group = (f'  <g fill="{col["CONE_C"]}" fill-rule="evenodd" '
                      f'transform="translate({tx:.3f} {ty:.3f}) '
                      f'scale({scale:.5f})">\n'
                      + '\n'.join('  ' + l for l in cone_body.splitlines())
                      + '\n  </g>')

        word_paths = text_to_paths(WORD, WORD_W, sx + sw / 2.0, BASELINE_Y)

        svg = (
            f'<svg xmlns="http://www.w3.org/2000/svg" '
            f'viewBox="0 0 {VB_W} {VB_H}">\n'
            f'  <polygon fill="{col["BACKDROP"]}" points="0 0 0 {VB_H} '
            f'{VB_W} {VB_H} {VB_W} {VB_H} {VB_W} 0 0 0"/>\n'
            f'  <rect fill="{col["PAPER"]}" x="2.71" y="2.71" width="82.92" '
            f'height="113.69"/>\n'
            f'  <rect fill="{col["SQUARE_C"]}" x="{sx}" y="{sy}" '
            f'width="{sw}" height="{sh}"/>\n'
            + cone_group + '\n'
            + f'  <g fill="{col["WORD_C"]}">\n' + word_paths + '\n  </g>\n'
            f'</svg>\n'
        )
        open(out_svg, 'w', encoding='utf-8').write(svg)
        print('wrote', out_svg)

        tmp = tempfile.mktemp(suffix='.png')
        cairosvg.svg2png(url=out_svg, write_to=tmp,
                         output_width=int(VB_W * 10),
                         output_height=int(VB_H * 10))
        im = Image.open(tmp).convert('RGB')
        im.save(out_jpg, quality=95)
        os.remove(tmp)
        print('wrote', out_jpg, im.size)


if __name__ == '__main__':
    main()
