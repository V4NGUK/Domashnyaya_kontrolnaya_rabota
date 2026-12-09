# Домашняя контрольная работа. Вариант 8

C++20, cpp-peglib (PEG), nlohmann/json. Преобразование учебного языка в JSON.
Сейчас реализованы числа вида `12.5` и `12.`.

Нужны CMake 3.20+, компилятор C++20 с `std::format` и интернет при первой сборке.
Зависимости загружаются в `.deps`, версии и SHA256 закреплены.

```text
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
build\Release\config8.exe --input input.cfg
```

Windows с Visual Studio: `run.bat --input input.cfg`, тесты: `run.bat test`.
`-i` заменяет `--input`; `--help` выводит справку. Файл: UTF-8, до 1 МиБ, BOM допустим.
JSON выводится в stdout, ошибки в stderr. Коды: 0 — успех, 1 — ошибка, 2 — неверные аргументы.

Функции: `convert` преобразует текст, `run` обрабатывает командную строку,
`read_input` читает файл, `main` запускает программу.
