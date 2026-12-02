# Домашнее задание № 2

Хеш-таблицы и эксперимент реализованы на C++17. Графики, снежинка Коха, кривые Гильберта и Серпинского строятся в Python 3.8 или новее. Используются стандартные библиотеки.

## Сборка и запуск в WSL Ubuntu

Если инструменты ещё не установлены, выполни в Ubuntu:

    sudo apt update
    sudo apt install -y build-essential cmake python3 unzip

Открой папку DZ2 с файлом CMakeLists.txt. Если проект работает в VS Code, открой эту папку в окне WSL. Выполни в терминале Ubuntu:

    sh run_hash.sh
    python3 python/plot_hash.py
    python3 python/fractals.py all

Скрипт run_hash.sh выполняет настройку CMake, сборку и запуск:

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ./build/bin/hash_lab results

В VS Code сочетание Ctrl+Shift+B запускает сборку и эксперимент. Из корня проекта графики можно открыть через Проводник командой explorer.exe results.

## Сборка и запуск в Windows

Нужны CMake и компилятор C++17. Подходит Visual Studio или Visual Studio Build Tools с компонентами C++ и CMake. Запусти Ctrl+Shift+B в VS Code или из PowerShell выполни:

    .\run_hash.cmd
    python python/plot_hash.py
    python python/fractals.py all

Если Python установлен через Windows Launcher, замени python на py -3.

## Подзадачи и функции

| Подзадача | Модуль и функции |
|---|---|
| Прямое связывание, обычные и сортированные цепочки | ChainedTable::insert_key и ChainedTable::find_key в src/hash_tables.cpp |
| Четыре обычных и два упорядоченных метода открытой адресации | OpenTable::insert_key, OpenTable::find_key и OpenTable::compute_address в src/hash_tables.cpp |
| 200 повторов эксперимента и запись CSV | run_experiment, measure_chains и measure_open_tables в src/experiment.cpp |
| Графики по CSV | read и chart в python/plot_hash.py |
| Снежинка Коха с задаваемым углом | koch_recursive и koch_iterative в python/fractals.py |
| Кривая Гильберта | hilbert_recursive и hilbert_iterative в python/fractals.py |
| Замкнутая кривая Серпинского | sierpinski в python/fractals.py и отдельный файл sierpinski_pseudocode.md |

Интерфейсы модулей C++ лежат в include, реализации и точка входа main.cpp — в src. Все объявления проекта C++, кроме main, находятся в пространстве имён dz2.

## Ошибки и проверки

Для ошибок C++ применяются исключения. Некорректная ёмкость вызывает std::invalid_argument. Ошибки записи CSV и нарушения инвариантов обрабатываются в main, программа выводит сообщение и завершает работу с ненулевым кодом. При вставке существующего ключа или попытке добавить ключ в заполненную таблицу возвращается false. Неверные аргументы командной строки обрабатываются до запуска эксперимента.

Проверки выполняются при каждом запуске. Для отдельного прогона используй CTest:

    ctest --test-dir build -C Release --output-on-failure

1. Вставка ключей с общим адресом, успешный и неуспешный поиск в обоих видах цепочек.
2. Поиск в пустом списке и пустой таблице, проверка длины пробной последовательности.
3. Отклонение дубликатов, заполнение таблиц ёмкостью 2, 12, 16 и 101 всеми шестью методами, поиск после заполнения и отказ при лишней вставке.
4. Отклонение нулевой, слишком малой и выходящей за допустимый диапазон ёмкости, а также нулевой границы генератора.
5. Ошибка при передаче неизвестного параметра командной строки.

Скрипт фракталов дополнительно проверяет совпадение координат рекурсивных и итеративных версий, число точек и отрезков, соседство точек Гильберта и замыкание кривой Серпинского.

## Примеры входа и результата

Эксперимент не требует ручного ввода. Пример строки файла results/open_addressing.csv:

    n,capacity,method,successful,unsuccessful
    90,101,ordered_double,2.394056,2.458460

Последние два столбца — среднее число проб при успешном и неуспешном поиске. Для цепочек считаются просмотренные узлы, для открытой адресации — фактически просмотренные ячейки.

Пример входных параметров снежинки:

    python3 python/fractals.py koch --angle 42.5 --depth 4
    python3 python/fractals.py hilbert --depth 5

Первый вызов строит снежинку из 768 отрезков и сохраняет results/koch_custom.svg. Второй строит кривую Гильберта и записывает results/hilbert.svg. Угол Коха задаётся в градусах и должен быть больше 0 и меньше 120. Допустимая глубина от 0 до 7.
