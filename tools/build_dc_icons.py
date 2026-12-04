"""Генерация иконок dc.Mentor (шишка) из вектора.

Источник — SVG-контур шишки (icons/src/dc.Mentor.cone.svg), заливка
оранжевая. Композиция: чёрный фон, шишка по высоте 80% размера иконки,
оранжевая окантовка 3.5% толщины: внешняя грань рамки совпадает с границей
канваса, радиус скругления 21.5% (как у ru.Mentor). Уголки за скруглением
прозрачные (RGBA). Без засветов на дуге: RGB под прозрачными пикселями
предварительно растягивается из соседних непрозрачных (иначе LANCZOS
подмешивает чёрный из-под альфы в крайние пиксели дуги). Рендер и обводка
выполняются на 8x суперсэмплинге, итог — LANCZOS (straight alpha).

Запуск из корня репозитория: python3 tools/build_dc_icons.py
"""
import os
import re
import tempfile

import cairosvg
from PIL import Image, ImageDraw, ImageFilter

SRC_SVG = 'icons/src/dc.Mentor.cone.svg'
NAVY = '#0E1B3E'
ORANGE = '#FF8A00'
SIZES = [172, 128, 108, 86]
SS = 8
CONE_FRAC = 0.80     # высота шишки от размера иконки
RADIUS_FRAC = 0.215  # радиус скругления, как у ru.Mentor (37/172)
BORDER_FRAC = 0.035  # толщина окантовки


def cone_svg_orange():
    """SVG контура с заменой заливки на оранжевую, во временном файле."""
    text = open(SRC_SVG, encoding='utf-8').read().replace(NAVY, ORANGE)
    m = re.search(r'viewBox="0 0 (\d+) (\d+)"', text)
    cw, ch = int(m.group(1)), int(m.group(2))
    fd, path = tempfile.mkstemp(suffix='.svg')
    os.close(fd)
    open(path, 'w', encoding='utf-8').write(text)
    return path, cw, ch


def extend_rgb(im):
    """RGB под alpha==0 продублировать из соседних непрозрачных пикселей.

    Кольца цвета растаскиваются за границу альфы на 3*SS пикселей — запас
    с многократным покрытием окна фильтра даунскейла.
    """
    alpha = im.split()[3]
    rgb = im.convert('RGB')
    have = alpha.point(lambda v: 255 if v > 0 else 0)
    for _ in range(3 * SS):
        dil = rgb.filter(ImageFilter.MaxFilter(3))
        rgb = Image.composite(rgb, dil, have)
        have = have.filter(ImageFilter.MaxFilter(3))
    return rgb


def build_icon(size, svg_path, cw, ch, out=None):
    n = size * SS
    canvas = Image.new('RGBA', (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(canvas)

    lw = max(2, round(BORDER_FRAC * n))
    radius = round(RADIUS_FRAC * n)
    # путь совпадает с границей канваса: внешняя грань рамки по самому
    # краю, PIL ведёт обводку внутрь от пути, снаружи остаётся альфа=0
    d.rounded_rectangle([0, 0, n - 1, n - 1], radius=radius,
                        fill=(0, 0, 0, 255))
    d.rounded_rectangle([0, 0, n - 1, n - 1], radius=radius,
                        outline=ORANGE, width=lw)

    h_c = round(CONE_FRAC * n)
    w_c = round(cw / ch * h_c)
    tmp = tempfile.mktemp(suffix='.png')
    cairosvg.svg2png(url=svg_path, write_to=tmp, output_width=w_c,
                     output_height=h_c)
    cone = Image.open(tmp).convert('RGBA')
    canvas.paste(cone, ((n - w_c) // 2, (n - h_c) // 2), cone)
    os.remove(tmp)

    rgba = extend_rgb(canvas)
    rgba.putalpha(canvas.split()[3])
    icon = rgba.resize((size, size), Image.Resampling.LANCZOS)
    out = out or f'icons/{size}x{size}/dc.Mentor.png'
    os.makedirs(os.path.dirname(out), exist_ok=True)
    icon.save(out, optimize=True)
    print('wrote', out, icon.mode)
    return icon


def main():
    svg_path, cw, ch = cone_svg_orange()
    try:
        master86 = None
        for size in SIZES:
            icon = build_icon(size, svg_path, cw, ch)
            if size == 86:
                master86 = icon
        # .ico по конвенции репозитория: один кадр 86x86
        out_ico = 'icons/ico/dc.Mentor.ico'
        master86.save(out_ico, sizes=[(86, 86)])
        print('wrote', out_ico)
        # Лаунчерные иконки Android: плотности как в android/res/drawable-*
        android_d = {'ldpi': 32, 'mdpi': 48, 'hdpi': 72, 'xhdpi': 96,
                     'xxhdpi': 144, 'xxxhdpi': 192}
        for dens, sz in android_d.items():
            build_icon(sz, svg_path, cw, ch,
                       out=f'icons/android-rustore/drawable-{dens}/icon.png')
    finally:
        os.remove(svg_path)

    # Контроль: углы прозрачные, рамка вплотную к краю канваса, на дуге
    # есть промежуточные значения альфы (AA), под альфой нет светлого мусора.
    out_paths = [f'icons/{s}x{s}/dc.Mentor.png' for s in SIZES]
    out_paths += [f'icons/android-rustore/drawable-{d}/icon.png'
                  for d in ('ldpi', 'mdpi', 'hdpi', 'xhdpi', 'xxhdpi',
                            'xxxhdpi')]
    for path in out_paths:
        im = Image.open(path)
        assert im.mode == 'RGBA', path
        px = im.load()
        n = im.size[0]
        assert px[0, 0][3] == 0 and px[n - 1, n - 1][3] == 0, path
        assert px[n // 2, 0][3] == 255, path
        inter = sum(1 for y in range(n) for x in range(n)
                    if 0 < px[x, y][3] < 255)
        assert inter > 50, f'{path}: нет AA на границе альфы'
        hidden = [px[x, y] for y in range(n) for x in range(n)
                  if px[x, y][3] == 0 and sum(px[x, y][:3]) > 3 * 40]
        assert not hidden, f'{path}: светлый RGB под alpha=0'
        print(f'{path}: RGBA, рамка по краю, AA={inter}, ОК')


if __name__ == '__main__':
    main()
