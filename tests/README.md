# Тесты «Ментора»

Единая точка размещения проверок (правило варианта B, 02.01.2027).

```
tests/
  run_all.sh     полный гейт: юниты + qmllint
  CMakeLists.txt диспетчер (enable_testing + обход подразделов)
  cpp/           QTest-юниты ядра (t_dcclass: строки, JSON, время DCClass);
                 собирается и из автономного каталога, и из корня при
                 -DMENTOR_TESTS=ON (по умолчанию выключен)
  qml/           (задел под qmltestrunner-сценарии)
  python/        (задел; pytest для приложений Qt-QML не ведётся)
  integration/   (задел; прогоны живого бинарника Android/Aurora вне CI)
```

Прогон: `bash tests/run_all.sh` или вручную
`cmake -S tests -B build-t && cmake --build build-t && ctest --test-dir build-t`.
Сборочные каталоги тестов (`build-t/`, любые `build-*/`) в git не попадают.
