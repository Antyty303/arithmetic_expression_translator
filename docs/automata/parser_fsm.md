# Синтаксический анализатор — детерминированный автомат со стеком

## Назначение

Проверяет, что входная последовательность токенов от лексера образует корректное 
арифметическое выражение, и "разрешает" профили операторов и констант: 
каждый `OperatorToken` из лексера заменяется на `ResolvedOperatorToken`
с профилем из реестра операторов, каждый `ConstantToken` из лексера
заменяется на `ResolvedConstantToken` с профилем из реестра констант.

## Входной алфавит

Σ = { `Number`, `Constant`, `Op(имя)`, `LParen`, `RParen`, `Comma`, `EOF` },
где `EOF` — конец входной последовательности.

Для `Op(имя)` вводим два подмножества по первому символу имени:

1. `Op_a` — имя начинается с латинской буквы или `_` (потенциальный вызов функции);
2. `Op_s` — имя начинается с любого другого символа.

## Алфавит стека

Γ = { `$`, `(` }

- `$` — маркер дна (начальное содержимое стека).

- `(` — обозначение структуры, хранящей контекст скобки:
`{ относится ли к функции (is_func), имя функ., позиция функ., число аргументов (arg_cnt) }`.

## Вспомогательные элементы

`S` - стек позиций в выходном векторе `resolved_tokens`. 
Хранит индексы для отложенной вставки `ResolvedOp_a`.

`pending_func` - запомиинает информацию о последнем токене принадлежащем `Op_a`.

`U` - множество операторов, принадлежащих `Op_s`, которые могут быть унарными.

## Состояния

Q = { `ExprStart`, `Operand`, `Operator`, `Function` }

| Состояние | Смысл |
|---|---|
| `ExprStart` | ожидается начало выражения (число, унарный оператор или `(`) |
| `Operand` | получен операнд или закрытая скобка, ожидается бинарный оператор или `)` |
| `Operator` | получен `Op_s`, ожидается операнд  |
| `Function` | получен `Op_a`, ожидается `(` |

- Начальное: `ExprStart`, стек = `[$]`, `S` пуст.

## Таблица переходов

Столбец «Стек-верх» показывает, что должно быть на вершине
стека для применения перехода. `*` — не проверяется.

| № | Состояние | Вход | Стек-верх | Действие | След. состояние |
|---|---|---|---|---|---|
| 1 | `ExprStart` | `Number` | `*` | `arg_cnt++` если в функции, возврат токена `Number` | `Operand` |
| 1 | `ExprStart` | `Constant` | `*` | `arg_cnt++` если в функции, возврат токена `Constant` | `Operand` |
| 2 | `ExprStart` | `Op_s ∩ U` | `*` | `arg_cnt++` если в функции, возврат токена `ResolvedOp(unary)` | `Operator` |
| 4 | `ExprStart` | `Op_s ∩ !U` | `*` | **ParseError** «operator \<op\> doesn't support 1 operand(s)» | — |
| 5 | `ExprStart` | `Op_a` | `*` | `arg_cnt++` если в функции, запоминаем `pending_func` | `Function` |
| 6 | `ExprStart` | `LParen` | `*` | `arg_cnt++` если в функции, push `(` (`is_func = false`), возврат токена `LParen` | `ExprStart` |
| 7 | `ExprStart` | `RParen` | `$` | **ParseError** «missing opening parenthesis» | — |
| 8 | `ExprStart` | `RParen` | `(` | **ParseError** «empty expression inside parentheses» | — |
| 9 | `ExprStart` | `EOF` | `$` | **accept** | — |
| 10 | `ExprStart` | `EOF` | `(` | **ParseError** «missing closing parenthesis» | — |
| 11 | `ExprStart` | `Comma` | `*` | **ParseError** «missing operand» | — |
| 12 | `Operand` | `Number` / `Constant` | `*` | **ParseError** "operand after operand" | — |
| 13 | `Operand` | `Op_s` | `*` | возврат токена `ResolvedOp(binary)` | `Operator` |
| 14 | `Operand` | `Op_a` | `*` | **ParseError** «missing operator» | — |
| 15 | `Operand` | `LParen` | `*` | **ParseError** "missing operator" | — |
| 16 | `Operand` | `RParen` | `(` | pop `(`, если `is_function = true`: вставить `ResolvedOp` на позицию из `S`, pop из `S`, возврат токена `RParen` | `Operand` |
| 17 | `Operand` | `RParen` | `$` | **ParseError** "missing opening parenthesis" | — |
| 18 | `Operand` | `Comma` | `*` | Если в функции: возврат `Comma`. Иначе — **ParseError** "unexpected comma" | `ExprStart` |
| 19 | `Operand` | `EOF` | `$` | **accept** | — |
| 20 | `Operand` | `EOF` | `(` | **ParseError** "missing closing parenthesis" | — |
| 21 | `Operator` | `Number` | `*` | возврат токена `Number` | `Operand` |
| 22 | `Operator` | `Constant` | `*` | возврат токена `Constant` | `Operand` |
| 23 | `Operator` | `Op_s` | `*` | **ParseError** "operator after operator" | — |
| 24 | `Operator` | `Op_a` | `*` | запоминаем `pending_func` | `Function` |
| 25 | `Operator` | `LParen` | `*` | push `(` (`is_func = false`), возврат токена `LParen` | `ExprStart` |
| 26 | `Operator` | `RParen` | `*` | **ParseError** "insufficient operands for operator" | — |
| 27 | `Operator` | `Comma` | `*` | **ParseError** "unexpected comma" | - |
| 28 | `Operator` | `EOF` | `*` | **ParseError** "insufficient operands for operator" | — |
| 29 | `Function` | `LParen` | `*` | push `Context(true)`, push в `S`, возврат `LParen` | `ExprStart` |
| 30 | `Function` | прочее | `*` | **ParseError** "expected '(' after function name"" | — |


## Позиции в ошибках

- `ParseError` — позиция токена, на котором парсер не смог продолжить.

- Для незакрытой скобки — позиция первой незакрытой `(`.

## Побочный выход

Помимо accept/reject, автомат строит выходной вектор токенов:
1. копирует `Number`, `LParen`, `RParen` без изменений и заменяет
2. `OperatorToken` на `ResolvedOperatorToken` с профилем из регистра операторов.
3. `ConstantToken` на `ResolvedConstantToken` с профилем из регистра токенов.

## Примеры

#### `2+3` → accept, `[Num(2), ResOp("+",2), Num(3)]`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `Num(2)` | `[$]` | → `Operand`, `Num(2)` |
| 2 | `Operand` | `Op("+")` | `[$]` | → `Operator`, `ResOp("+",binary)` |
| 3 | `Operator` | `Num(3)` | `[$]` | → `Operand`, `Num(3)` |
| 4 | `Operand` | `EOF` | `[$]` | **accept** |

#### `2+-3` → **ParseError** `[3] оператор после оператора, ожидался операнд`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `Num(2)` | `[$]` | → `Operand` |
| 2 | `Operand` | `Op("+")` | `[$]` | → `Operator` |
| 3 | `Operator` | `Op("-")` | `[$]` | **ParseError**, pos второго `-` |

#### `-2/7` → accept, `[ResOp("-",1), Num(2), ResOp("/",2), Num(7)]`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `Op("-")` | `[$]` | → `Operator`, `ResOp("-", unary)` |
| 2 | `Operator` | `Num(2)` | `[$]` | → `Operand` |
| 3 | `Operand` | `Op("/")` | `[$]` | → `Operator`, `ResOp("/", binary)` |
| 4 | `Operator` | `Num(7)` | `[$]` | → `Operand` |
| 5 | `Operand` | `EOF` | `[$]` | **accept** |

### `max(1, 2)` → accept, `[ResOp("max",2), LParen, Num(1), Comma, Num(2), RParen]`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `Op_a("max")` | `[$]` | → `Function`, `pending_func="max"` |
| 2 | `Function` | `LParen` | `[$]` | push `Context(true, "max", arg_count=0)`, push `S`, → `ExprStart` |
| 3 | `ExprStart` | `Num(1)` | `[$]` | `arg_count=1`, → `Operand`, `Num(1)` |
| 4 | `Operand` | `Comma` | `[$]` | → `ExprStart`, `Comma` |
| 5 | `ExprStart` | `Num(2)` | `[$]` | `arg_count=2`, → `Operand`, `Num(2)` |
| 6 | `Operand` | `RParen` | `[$]` | pop `Context`, вставка `ResOp("max",2)`, → `Operand`, `RParen` |
| 7 | `Operand` | `EOF` | `[$]` | **accept** |

#### `(2)(3)` → **ParseError** `[4] отсутствует оператор`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `LParen` | `[$]` | push `(` |
| 2 | `ExprStart` | `Num(2)` | `[$(]` | → `Operand` |
| 3 | `Operand` | `RParen` | `[$(]` | pop `(` → `Operand` |
| 4 | `Operand` | `LParen` | `[$]` | **ParseError**, pos `(` = 4 |