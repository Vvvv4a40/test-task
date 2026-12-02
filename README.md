# Touchstone Viewer

Qt/QML приложение для загрузки Touchstone-файлов с S11 в формате `# Hz S RI R 50` и отображения графика `S11 LogMag` без QtCharts/QtGraphs.

## Возможности

- загрузка локального `.s1p`/Touchstone-файла;
- проверка заголовка, количества чисел в строках данных и возрастающего порядка частот;
- расчет `LogMag = 20 * log10(sqrt(real^2 + imag^2))`;
- собственная 2D-отрисовка графика через QML `Canvas`;
- сообщения об ошибках при невозможности открыть файл или при некорректном формате.

## Требования

- Windows;
- Qt 5.15 или Qt 6.x с модулями `Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `Widgets`;
- CMake 3.21+;
- компилятор C++17.

## Сборка

Пример для Qt 6 на Windows:

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.6.3\msvc2019_64"
cmake --build build --config Release
```

Для MinGW укажите путь к своему Qt kit и генератор, например:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:\Qt\6.6.3\mingw_64"
cmake --build build --config Release
```

Запуск:

```powershell
.\build\Release\touchstone_viewer.exe
```

Для single-config генераторов вроде MinGW исполняемый файл обычно будет в `.\build\touchstone_viewer.exe`.

## VS Code

Не запускайте `src/main.cpp` кнопкой `Run Code` или задачей вида `g++ main.cpp`. Это Qt-приложение, и для него нужны Qt headers, libraries, `moc` и ресурсы, поэтому один файл напрямую не соберется.

В VS Code используйте `Terminal -> Run Task...`:

- `run: parser smoke` - быстрый тест парсера обычным `g++`;
- `build: Qt app` - сборка полного приложения через CMake. При запуске укажите путь к Qt kit, например `C:\Qt\6.6.3\mingw_64`.

Тестовый файл находится в `touchstone/sample.s1p`.

## Тесты

Парсер отделен от Qt и покрыт smoke-тестом:

```powershell
cmake --build build --target touchstone_parser_tests --config Release
ctest --test-dir build -C Release
```

## Deploy для Windows

После Release-сборки выполните:

```powershell
.\scripts\deploy_windows.ps1 -BuildDir build -Configuration Release
```

Скрипт вызывает `windeployqt` и докладывает рядом с `touchstone_viewer.exe` нужные Qt DLL и QML-зависимости.
