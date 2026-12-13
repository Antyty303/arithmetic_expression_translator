# Синтаксический анализатор — детерминированный автомат со стеком

## Назначение

Проверяет, что входная последовательность токенов от лексера образует 
корректное арифметическое выражение, и "разрешает" профили операторов: 
каждый `OperatorToken` из лексера заменяется на `ResolvedOperatorToken`
с профилем из реестра (`unary +`/`binary +` и т. д.).

## Входной алфавит

Σ = { `Number`, `Op(имя)`, `LParen`, `RParen`, `EOF` },
где `EOF` — конец входной последовательности.

## Алфавит стека

Γ = { `$`, `(` }

\- `$` — маркер дна (начальное содержимое стека).

\- `(` — открывающая скобка (push при встрече `LParen`).

## Состояния

Q = { `ExprStart`, `Operand`, `Operator` }

| Состояние | Смысл |
|---|---|
| `ExprStart` | ожидается начало выражения (число, унарный оператор или `(`) |
| `Operand` | получен операнд или закрытая скобка, ожидается бинарный оператор или `)` |
| `Operator` | получен оператор  |

\- Начальное: `ExprStart`, стек = `[$]`.

## Таблица переходов

Столбец «Стек-верх» показывает, что должно быть на вершине
стека для применения перехода. `*` — не проверяется.

| № | Состояние | Вход | Стек-верх | Действие | След. состояние |
|---|---|---|---|---|---|
| 1 | `ExprStart` | `Number` | `*` | возврат токена `Number` | `Operand` |
| 2 | `ExprStart` | `Op("+")` | `*` | возврат токена `ResolvedOp("+", unary, arity=1)` | `Operator` |
| 3 | `ExprStart` | `Op("-")` | `*` | возврат токена `ResolvedOp("-", unary, arity=1)` | `Operator` |
| 4 | `ExprStart` | `Op("*")` / `Op("/")` | `*` | **ParseError** «operator \<op\> doesn't support 1 operand(s)» | — |
| 5 | `ExprStart` | `LParen` | `*` | push `(`, возврат токена `LParen` | `ExprStart` |
| 6 | `ExprStart` | `RParen` | `$` | **ParseError** «missing opening parenthesis» | — |
| 7 | `ExprStart` | `RParen` | `(` | **ParseError** «empty expression inside parentheses» | — |
| 8 | `ExprStart` | `EOF` | `$` | **accept** | — |
| 9 | `ExprStart` | `EOF` | `(` | **ParseError** «missing closing parenthesis» | — |
| 10 | `Operand` | `Number` | `*` | **ParseError** "operand after operand" | — |
| 11 | `Operand` | `Op("+"/"-"/"*"/"/")` | `*` | возврат токена `ResolvedOp(op, binary, arity=2)` | `Operator` |
| 12 | `Operand` | `LParen` | `*` | **ParseError** "missing operator" | — |
| 13 | `Operand` | `RParen` | `(` | pop `(`, возврат токена `RParen` | `Operand` |
| 14 | `Operand` | `RParen` | `$` | **ParseError** "missing opening parenthesis" | — |
| 15 | `Operand` | `EOF` | `$` | **accept** | — |
| 16 | `Operand` | `EOF` | `(` | **ParseError** "missing closing parenthesis" | — |
| 17 | `Operator` | `Number` | `*` | возврат токена `Number` | `Operand` |
| 18 | `Operator` | `Op(...)` | `*` | **ParseError** "operator after operator" | — |
| 19 | `Operator` | `LParen` | `*` | push `(`, возврат токена `LParen` | `ExprStart` |
| 20 | `Operator` | `RParen` | `*` | **ParseError** "insufficient operands for operator" | — |
| 21 | `Operator` | `EOF` | `*` | **ParseError** "insufficient operands for operator" | — |

## Позиции в ошибках

\- `ParseError` — позиция токена, на котором парсер не смог продолжить.

\- Для незакрытой скобки — позиция первой незакрытой `(`.

## Побочный выход

Помимо accept/reject, автомат строит выходной вектор токенов:
копирует `Number`, `LParen`, `RParen` без изменений и заменяет
`OperatorToken` на `ResolvedOperatorToken` с профилем из
`OperatorRegistry::find(name, arity)`.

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

#### `(2+3` → **ParseError** `[1] отсутствует закрывающая скобка`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `LParen` | `[$]` | push `(`, → `ExprStart` |
| 2 | `ExprStart` | `Num(2)` | `[$(]` | → `Operand` |
| 3 | `Operand` | `Op("+")` | `[$(]` | → `Operator` |
| 4 | `Operator` | `Num(3)` | `[$(]` | → `Operand` |
| 5 | `OperatoOperandr` | `EOF` | `[$(]` | **ParseError**, pos `(` = 1 |

#### `(2)(3)` → **ParseError** `[4] отсутствует оператор`

| Шаг | Сост. | Вход | Стек | Действие |
|---|---|---|---|---|
| 1 | `ExprStart` | `LParen` | `[$]` | push `(` |
| 2 | `ExprStart` | `Num(2)` | `[$(]` | → `Operand` |
| 3 | `Operand` | `RParen` | `[$(]` | pop `(` → `Operand` |
| 4 | `Operand` | `LParen` | `[$]` | **ParseError**, pos `(` = 4 |

