"""Генерация адаптивной иконки Android (large + светлый фон).

AOSP Launcher3 (Android 8+) bitmap без адаптивных ресурсов уменьшает и
кладёт на непрозрачную плашку. Прозрачный фон (#00000000) этот лаунчер
композитит в чёрный — поэтому фон белый: на светлом ящике приложений
это выглядит прозрачно. Foreground - арт 66% канваса (безопасная зона
лаунчера, артефакты не обрезаются маской), источник - готовый AA-мастер
icons/172x172/ru.Mentor.png (flat-арт, LANCZOS-апскейл без потерь).

Запуск из корня репозитория: python3 tools/rebuild_android_icon.py
"""
import os

from PIL import Image

SRC = "icons/172x172/ru.Mentor.png"
CANVAS = 432  # плотность xxxhdpi адаптивной иконки (108dp * 4)

ADAPTIVE_XML = """<?xml version="1.0" encoding="utf-8"?>
<!-- Адаптивная иконка: фон белый (прозрачный композитится лаунчером в
     чёрный), artwork 66% канваса (безопасная зона). -->
<adaptive-icon xmlns:android="http://schemas.android.com/apk/res/android">
    <background android:drawable="@color/icon_background"/>
    <foreground android:drawable="@drawable/ic_launcher_foreground"/>
</adaptive-icon>
"""

COLORS_XML = """<?xml version='1.0' encoding='utf-8'?>
<resources>
    <color name="icon_background">#FFFFFFFF</color>
</resources>
"""


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    art = Image.open(os.path.join(root, SRC)).convert("RGBA")
    fg = Image.new("RGBA", (CANVAS, CANVAS), (0, 0, 0, 0))
    side = int(CANVAS * 0.66)
    fg.alpha_composite(art.resize((side, side), Image.Resampling.LANCZOS),
                       ((CANVAS - side) // 2, (CANVAS - side) // 2))
    res = os.path.join(root, "android", "res")
    nodpi = os.path.join(res, "drawable-nodpi")
    anydpi = os.path.join(res, "drawable-anydpi-v26")
    os.makedirs(nodpi, exist_ok=True)
    os.makedirs(anydpi, exist_ok=True)
    fg.save(os.path.join(nodpi, "ic_launcher_foreground.png"), optimize=True)
    with open(os.path.join(anydpi, "icon.xml"), "w", encoding="utf-8") as f:
        f.write(ADAPTIVE_XML)
    with open(os.path.join(res, "values", "colors.xml"), "w", encoding="utf-8") as f:
        f.write(COLORS_XML)
    px = fg.load()
    assert px[CANVAS // 2, CANVAS // 2][3] == 255, "центр не крытый"
    semi = sum(1 for p in fg.getdata() if 0 < p[3] < 255)
    print("foreground %dx%d, AA-пикселей=%d" % (CANVAS, CANVAS, semi))
    print("готово: drawable-anydpi-v26/icon.xml, drawable-nodpi/ic_launcher_foreground.png")


if __name__ == "__main__":
    main()
