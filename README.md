# Arithmetic Expression Translator

Консольный транслятор арифметических выражений на C++20. Программа выполняет лексический и синтаксический анализ, переводит выражение в постфиксную (обратную польскую) запись и вычисляет результат.

Проект построен как классический конвейер:

```
строка → Lexer → Parser → PostfixConverter → Evaluator → double
```

## Возможности

- Числа с плавающей точкой: `0`, `42`, `0.5`, `12.34`.
- Константы: `pi`, `e`, `ln2`, `ln10`, `sqrt2`, `phi`.
- Унарные операторы: `+`, `-`, `~`.
- Бинарные операторы: `+`, `-`, `*`, `/`, `**`, `pow`, `<<`, `>>`, `&`, `^`, `|`.
- Функции: `sqrt`, `sin`, `cos`, `tan`, `arcsin`, `arccos`, `arctan`, `exp`, `log`, `log2`, `log10`, `abs`, `floor`, `ceil`, `round`, `max`, `min`.
- Скобки и запятые для вызовов функций.
- Приоритеты и ассоциативность операторов.
- Проверки области определения и конечности результата.
- Диагностика ошибок с позицией и контекстом.
- REPL-режим и пакетная обработка файла.
- Модульные и интеграционные тесты на GoogleTest.
- Собственные контейнеры `my::vector` и `my::stack` из `3rdparty/my_libcpp`.

## Сборка

Требования:

- CMake ≥ 3.20;
- компилятор с поддержкой C++20;
- инициализированные подмодули `3rdparty/gtest` и `3rdparty/my_libcpp`.

```bash
git submodule update --init --recursive
cmake -S . -B build
cmake --build build
```

Запуск тестов:

```bash
ctest --test-dir build --output-on-failure
```

## Использование

### REPL

```bash
./build/app/translator
```

Пример:

```
>>> 2+3
5
>>> sin(pi/2)
1
>>> 1/0
Error at pos 2: division by zero.
  1/0
   ^
```

### Обработка файла

```bash
./build/app/translator expressions.txt
```

Пустые строки и строки-комментарии, начинающиеся с `#`, пропускаются. Для каждой обработанной строки выводится:

```
line N: результат
```

## Синтаксис

### Числа

- Целая часть обязательна: `.5` — ошибка.
- Дробная часть после точки обязательна: `1.` — ошибка.
- Ведущие нули запрещены: `01`, `00.5` — ошибка.

### Имена

Имя начинается с латинской буквы или `_`, далее допускаются буквы, цифры и `_`.

- Если сразу после имени стоит `(`, слово трактуется как имя функции.
- Иначе слово трактуется как имя константы.

Имя функции должно непосредственно примыкать к `(`: `sin(0)` корректно, `sin (0)` приведёт к ошибке неизвестной константы `sin`.

### Операторы

| Оператор | Арность | Приоритет | Ассоциативность | Смысл |
|---|---:|---:|---|---|
| функции `sqrt`, `sin`, `cos`, `tan`, `arcsin`, `arccos`, `arctan`, `exp`, `log`, `log2`, `log10`, `abs`, `floor`, `ceil`, `round` | 1 | 5 | левая | математические функции |
| `max`, `min` | 1..∞ | 5 | левая | функции с переменным числом аргументов |
| `+`, `-`, `~` (унарные) | 1 | 4 | левая | унарный плюс, минус, битовое НЕ |
| `pow`, `**` | 2 | 3 | правая | возведение в степень |
| `*`, `/` | 2 | 2 | левая | умножение, деление |
| `+`, `-` (бинарные) | 2 | 1 | левая | сложение, вычитание |
| `<<`, `>>` | 2 | 0 | левая | битовые сдвиги |
| `&` | 2 | −1 | левая | битовое И |
| `^` | 2 | −2 | левая | битовое исключающее ИЛИ |
| `|` | 2 | −3 | левая | битовое ИЛИ |

Запятая допустима только внутри вызова функции.

## Примеры выражений

| Вход | Результат |
|---|---|
| `2+3` | `5` |
| `2+3*4` | `14` |
| `(1+2)*3` | `9` |
| `-2/7` | `-0.285714285714286` |
| `2**3**2` | `512` |
| `sin(cos(0))` | `0.666366745392881` |
| `max(1, 2, 3)` | `3` |
| `pow(2+1, 2)` | `9` |
| `1 << 8` | `256` |
| `5 & 3` | `1` |
| `pi*2 + e/3` | `7.18933042457163` |

## Ошибки

Ошибки представлены иерархией исключений:

- `LexError` — лексические ошибки;
- `ParseError` — синтаксические ошибки;
- `EvalError` — ошибки вычисления.

Все они наследуются от `TranslatorError`, хранят позицию и описание. В консольном выводе используется формат:

```
Error at pos N: описание
  исходная строка
  ^
```

Примеры:

| Вход | Ошибка |
|---|---|
| `.` | `Error at pos 1: missing integer part.` |
| `1.` | `Error at pos 2: missing fractional part.` |
| `00123` | `Error at pos 1: leading zero.` |
| `2 + $ 3` | `Error at pos 5: invalid character.` |
| `a > b` | `Error at pos 3: invalid operator '>' (expected '>>').` |
| `()` | `Error at pos 2: empty expression inside parentheses.` |
| `2+-3` | `Error at pos 3: operator after operator.` |
| `(2)(3)` | `Error at pos 4: missing operator.` |
| `(2+3` | `Error at pos 1: missing closing parenthesis.` |
| `2+` | `Error at pos 2: insufficient operands for operator.` |
| `*2` | `Error at pos 1: operator '*' doesn't support 1 operand(s).` |
| `abc` | `Error at pos 1: unknown constant 'abc'.` |
| `1, 2` | `Error at pos 2: unexpected comma.` |
| `1/0` | `Error at pos 2: division by zero.` |
| `sqrt(-1)` | `Error at pos 1: sqrt: argument must be non-negative.` |
| `log(0)` | `Error at pos 1: log: argument must be positive.` |
| `arcsin(2)` | `Error at pos 1: arcsin: argument must be in [-1, 1].` |
| `pow(0, -1)` | `Error at pos 1: pow: zero raised to a negative power.` |
| `pow(-2, 0.5)` | `Error at pos 1: pow: negative base with non-integer exponent.` |
| `1 << 64` | `Error at pos 3: shift amount out of range.` |

## Структура проекта

```
.
├── 3rdparty/
│   ├── gtest/                 # GoogleTest
│   └── my_libcpp/             # my::vector, my::stack
├── app/
│   ├── CMakeLists.txt
│   └── main.cpp               # точка входа, REPL и файловый режим
├── docs/
│   ├──automata/
│      ├── lexer_fsm.md           # спецификация автомата лексера
│      └── parser_fsm.md          # спецификация автомата парсера
├── examples/                  # примеры входных файлов
├── include/                   # публичные заголовки ядра
│   ├── constant_registry.h
│   ├── errors.h
│   ├── evaluator.h
│   ├── lexer.h
│   ├── operator_registry.h
│   ├── parser.h
│   ├── postfix_converter.h
│   └── token.h
├── src/
│   ├── CMakeLists.txt
│   ├── constant_registry.cpp
│   ├── evaluator.cpp
│   ├── lexer.cpp
│   ├── operator_registry.cpp
│   ├── parser.cpp
│   └── postfix_converter.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── test_converter.cpp
│   ├── test_evaluator.cpp
│   ├── test_integration.cpp
│   ├── test_lexer.cpp
│   └── test_parser.cpp
├── CMakeLists.txt
├── README.md
└── .gitignore, .gitmodules
```

## Архитектура

### Ядро `translator_core`

Статическая библиотека, включающая:

- `Lexer::tokenize` — преобразует строку в вектор токенов.
- `Parser::parse` — проверяет синтаксис и разрешает константы/операторы через реестры.
- `PostfixConverter::convert` — переводит инфиксную запись в постфиксную алгоритмом сортировочной станции.
- `Evaluator::evaluate` — вычисляет постфиксное выражение на стеке.
- `ConstantRegistry`, `OperatorRegistry` — синглтоны с профилями констант и операторов.
- `Token` и производные — иерархия токенов.
- `TranslatorError`, `LexError`, `ParseError`, `EvalError` — иерархия исключений.

### Приложение `translator`

Исполняемый файл `app/main.cpp`:

- без аргументов запускает REPL;
- с одним аргументом читает файл;
- обрабатывает исключения и выводит диагностику.

### Тесты

Каждый `test_*.cpp` собирается в отдельный исполняемый файл, линкуется с `translator_core` и `GTest::gtest_main`. Тесты обнаруживаются через `gtest_discover_tests(... DISCOVERY_MODE PRE_TEST)`.

## Документация

- `docs/lexer_fsm.md` — состояния, таблица переходов и примеры ошибок лексера.
- `docs/parser_fsm.md` — автомат со стеком, состояния, обработка функций и скобок, примеры.

## Ограничения и идеи развития

- В `operator_registry.cpp` комментарии содержат повреждённую кодировку.
- Лямбды для `pow` и `**` дублируются — можно вынести общую функцию.
- Битовые операции приводят `double` к `long long` без проверки диапазона; сдвиг отрицательного значения потенциально является UB.
- Дробные значения для битовых операций и сдвигов молча усекаются.
- Не покрыты тестами `ConstantRegistry`, `OperatorRegistry`, `format_error_with_context` и `main`; отсутствуют тесты на неизвестную функцию, неверную арность функции и приоритет унарного минуса относительно степени.
- В `docs/lexer_fsm.md` состояние `IntPart` указано дважды.
