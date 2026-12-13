# Лексер — детерминированный конечный автомат

## Назначение

Преобразует исходную строку в последовательность токенов. Пробелы игнорируются.

## Алфавит входа

Σ = { `0`, `1`, …, `9`, `.`, `a`, …, `z`, `A`, …, `Z`, `,`, `+`, `-`, `*`, `/`, `~`, `&`, `^`, `|`, `<`, `>`, `(`, `)`, `␣` },
где `␣` — любой пробельный символ (space, tab, newline).

## Алфавит выхода

Токены: `Number`, `Constant`, `Operator`, `LParen`, `RParen`, `Comma`.

## Состояния

Q = { `Start`, `Less`, `Greater`, `Star`, `WordPart`, `IntZero`, `IntPart`, `IntPart`, `Dot`, `FracPart` }

| Состояние | Смысл |
|---|---|
| `Start` | начало нового токена и начальное состояние|
| `Less` | прочитан `<`, ожидаем второй `<` |
| `Greater` | прочитан `>`, ожидаем второй `>` |
| `Star` | прочитана `*`, ожидаем вторую `*` |
| `WordPart` | читаем буквенное имя (константу или функцию) |
| `IntZero` | прочитан `0` — первая цифра числа |
| `IntPart` | прочитана `1..9` — первая цифра числа, читаем целую часть |
| `Dot` | прочитана `.`, ждём первую дробную цифру |
| `FracPart` | читаем дробную часть |

## Таблица переходов

| № | Состояние | Символ | Действие | След. состояние |
|---|---|---|---|---|
| 1 | `Start` | `0` | накапливаем | `IntZero` |
| 2 | `Start` | `1..9` | накапливаем | `IntPart` |
| 3 | `Start` | `a..Z` | накапливаем | `WordPart` |
| 4 | `Start` | `,` | возвращаем токен `Comma` | `Start` |
| 5 | `Start` | `+ - / ~ & ^ |` | возвращаем токен `Operator` | `Start` |
| 6 | `Start` | `(` | возвращаем токен `LParen` | `Start` |
| 7 | `Start` | `)` | возвращаем токен `RParen` | `Start` |
| 8 | `Start` | `<` | накапливаем | `Less` |
| 9 | `Start` | `>` | накапливаем | `Greater` |
| 10 | `Start` | `*` | накапливаем | `Star` |
| 11 | `Start` | `␣` | — | `Start` |
| 12 | `Start` | `.` | **LexError** «missing integer part» (позиция = `.`) | — |
| 13 | `Start` | прочее / EOF | **LexError** «invalid character» (позиция = символ) | — |
| 14 | `Less` | `<` | возвращаем токен `Operator` | `Start` |
| 15 | `Less` | прочее / EOF | **LexError** «Invalid operator '<' (expected '<<').» (позиция = символ '<') | — |
| 16 | `Greater` | `>` | возвращаем токен `Operator` | `Start` |
| 17 | `Greater` | прочее / EOF | **LexError** «Invalid operator '>' (expected '>>').» (позиция = символ '>') | — |
| 18 | `Star` | `*` | возвращаем токен `Operator` | `Start` |
| 19 | `Star` | прочее / EOF | возвращаем токен `Operator`, реобработка | `Start` |
| 20 | `WordPart` | `0..9 a..Z` | накапливаем | `WordPart` |
| 21 | `WordPart` | `(` | возвращаем токены `Operator` и `LParen` | `Start` |
| 22 | `WordPart` | прочее / EOF | возвращаем токен `Constant`, реобработка | `Start` |
| 23 | `IntZero` | `0..9` | **LexError** «leading zero» (позиция = начало токена) | — |
| 24 | `IntZero` | `.` | накапливаем | `Dot` |
| 25 | `IntZero` | прочее / EOF | возвращаем токен `Number`, реобработка | `Start` |
| 26 | `IntPart` | `0..9` | накапливаем | `IntPart` |
| 27 | `IntPart` | `.` | накапливаем | `Dot` |
| 28 | `IntPart` | прочее / EOF | возвращаем токен `Number`, реобработка | `Start` |
| 29 | `Dot` | `0..9` | накапливаем | `FracPart` |
| 30 | `Dot` | прочее / EOF | **LexError** «missing fractional part» (позиция = `.`) | — |
| 31 | `FracPart` | `0..9` | накапливаем | `FracPart` |
| 32 | `FracPart` | прочее / EOF | возвращаем токен `Number`, реобработка | `Start` |

*реобработка — на следующей итерации внешний цикл не сдвигает индекс, `Start` обрабатывает этот же символ как новый токен.

## Позиция токена

`position\_` в токене — 0-based, индекс первого символа токена в исходной строке (пробелы учитываются при подсчёте).

## Примеры

| Вход | Токены (тип, значение, позиция) |
|---|---|
| `2+3` | `Number(2, 0)`, `Op("+", 1)`, `Number(3, 2)` |
| ` 2 + 3 ` | `Number(2, 1)`, `Op("+", 3)`, `Number(3, 5)` |
| `0.5` | `Number(0.5, 0)` |
| `12.34` | `Number(12.34, 0)` |
| `0` | `Number(0, 0)` |
| `0.0` | `Number(0, 0)` |

## Примеры ошибок

| Вход | Состояние при ошибке | Сообщение и позиция |
|---|---|---|
| `.` | `Start` | `Error at pos 1: missing integer part` |
| `.1` | `Start` | `Error at pos 1: missing integer part` |
| `1.` | `Dot` | `Error at pos 2: missing fractional part` |
| `1..2` | `Dot` | `Error at pos 2: missing fractional part` |
| `1.2.3` | `Start` | `Error at pos 4: missing integer part` |
| `01` | `IntZero` | `Error at pos 1: leading zero` |
| `00123` | `IntZero` | `Error at pos 1: leading zero` |
| `2 + $ 3` | `Start` | `Error at pos 5: invalid character` |

