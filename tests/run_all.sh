#!/usr/bin/env bash
# Полный гейт «Ментора»: юниты QTest (+ qmllint, если есть .qml).
# Использование: bash tests/run_all.sh
set -u
KORNE="$(cd "$(dirname "$0")/.." && pwd)"
STATUS=0

echo "===== 1) ЮНИТЫ QTest ====="
cmake -S "$KORNE/tests" -B "$KORNE/tests/build-t" >/dev/null \
	&& cmake --build "$KORNE/tests/build-t" -j8 >/dev/null \
	&& QT_QPA_PLATFORM=offscreen ctest --test-dir "$KORNE/tests/build-t" --output-on-failure \
	|| STATUS=1

echo "===== 2) QMLLINT ====="
if ls "$KORNE"/qml/**/*.qml >/dev/null 2>&1 || find "$KORNE" -name '*.qml' -not -path '*/build*' | grep -q .; then
	QMLLINT=/usr/lib/qt6/bin/qmllint
	[ -x "$QMLLINT" ] || QMLLINT=$(find "$HOME/Qt6" -path '*qmllint' -type f 2>/dev/null | head -1)
	E=$("$QMLLINT" $(find "$KORNE" -name '*.qml' -not -path '*build*') 2>&1 | grep -c '^Error')
	echo "qmllint ошибок: $E"
	[ "$E" -eq 0 ] || STATUS=1
else
	echo "qml-файлов нет - пропуск"
fi

if [ $STATUS -eq 0 ]; then echo "ГЕЙТ: ЗЕЛЁНЫЙ"; else echo "ГЕЙТ: ЕСТЬ ПРОВАЛЫ"; fi
exit $STATUS
