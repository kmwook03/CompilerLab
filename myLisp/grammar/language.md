# myLisp 언어 설계

## 1. 어휘 구조 (Lexical Structure)

```
keyword  → = | + | - | * | / | % | < | > | <= | >= | == | !=
         | def | lambda | if | cond | and | or | quote
         | class | new | get | put | send
boolean  → #t | #f
letter   → [a-zA-Z]
digit    → [0-9]
id       → letter (letter | digit)*
integer  → -? digit+
string   → " [^"\n]* " | ' [^'\n]* '
comment  → ; [^\n]*
```

- 한 글자짜리 구두점 `( ) [ ] { }`은 정의에 넣지 않고 그 문자 자체를 토큰으로 쓴다.
- 공백, 탭, 개행, 주석은 무시한다.
- 정의의 순서가 중요하다. `def`는 `id`보다 먼저 정의되어 있으므로 키워드가 된다. 단, flex는 가장 긴 매치를 먼저 고르므로 `define`은 `id`가 된다.
- 과제 명세의 `id → letter+`를 확장해서, 첫 글자 뒤에는 숫자도 허용한다(`x1`, `addInterest`).
- 문자열 안의 escape(`\n` 등)는 지원하지 않는다.
- 작은따옴표는 문자열에 쓰기 때문에 `'x` 형태의 quote 축약은 없다. quote는 `(quote x)`로만 쓴다.

## 2. 구문 구조 (Syntactic Structure)

### 2.1 S-식 문법 (CFG)

```
Program → Sexps
Sexps   → ε
        | Sexp Sexps
Sexp    → Atom
        | List
        | Vector
        | Set
Atom    → keyword | id | integer | boolean | string
List    → ( Sexps )
Vector  → [ Sexps ]
Set     → { Sexps }
```

| 소스         | AST                |
|-------------|---------------------|
| `[1 2 3]`   | `(vec 1 2 3)`       |
| `{1 2 3}`   | `(set 1 2 3)`       |

### 2.2 특수 형식 (Special Forms)

아래 형식은 의미 분석과 평가 단계에서 따로 구별한다.

* 따옴표로 감싼 것: 단말
* `{ }`: 0회 이상 반복
* `[ ]`: 생략 가능
* `+`: 1회 이상 반복

```
Define  → '(' '=' Target Sexp ')'
Def     → '(' 'def' Target '(' {Target} ')' Sexp+ ')'
Lambda  → '(' 'lambda' '(' {Target} ')' Sexp+ ')'
If      → '(' 'if' Sexp Sexp Sexp ')'
Cond    → '(' 'cond' { '(' Sexp Sexp+ ')' } ')'
And     → '(' 'and' {Sexp} ')'
Or      → '(' 'or' {Sexp} ')'
Quote   → '(' 'quote' Sexp ')'
Class   → '(' 'class' id [id] '(' {Target} ')' {Def} ')'
New     → '(' 'new' id {Sexp} ')'
Get     → '(' 'get' Sexp id ')'
Put     → '(' 'put' Sexp id Sexp ')'
Send    → '(' 'send' Sexp id {Sexp} ')'
Call    → '(' Sexp {Sexp} ')'

Target  → id | '(' id Type ')'
Type    → int | bool | str | sym | list | vec | set | fn | any | id(클래스 이름)
```

## 3. 의미 (Semantics)

### 3.1 프로그램 실행

- 프로그램은 최상위 S-식을 차례로 하나씩 처리한다. 각 S-식마다 타입 검사를 한 뒤 평가한다.
- 평가 결과가 `void`가 아니면 결과 값을 출력한다. 

  - `void`를 반환하는 것: `=`, `def`, `class`, `put`, `print`, `push`, `setnth`
- 타입 오류가 있으면 `type error: ...`를 출력하고, 그 S-식은 실행하지 않는다.
- 실행 중 오류가 나면 `error: ...`를 출력한다.
- 두 경우 모두 처리를 멈추지 않고 다음 S-식으로 넘어간다.
- 유효 범위는 정적(lexical) 범위다. 함수는 자신이 정의된 환경을 기억한다(클로저).

### 3.2 값과 출력 형식

| 타입   | 값의 예                 | 최상위 출력          |
|--------|-------------------------|----------------------|
| `int`  | `12`, `-3`              | `12`                 |
| `bool` | `#t`, `#f`              | `#t`                 |
| `str`  | `"hi"`, `'hi'`          | `"hi"`               |
| `sym`  | `(quote abc)`           | `abc`                |
| `list` | `()`, `(list 1 2)`      | `(1 2)`              |
| `vec`  | `[1 2]`                 | `[1 2]`              |
| `set`  | `{1 2}`                 | `{1 2}`              |
| `fn`   | `lambda`, `def`, 내장함수 | `#<fn>`             |
| 클래스 | `(class Point ...)`     | `#<class Point>`     |
| 객체   | `(new Point 3 4)`       | `#<Point x=3 y=4>`   |

### 3.3 특수 형식

**`(= id e)`, `(= (id T) e)`**
`e`를 평가해서 현재 환경에 `id`를 정의한다. 타입 `T`를 붙이면 `e`가 `T`와 호환되어야 한다. 한 번 타입을 붙여 정의한 이름은 그 범위 안에서 타입이 고정된다. 키워드는 정의할 수 없다.
```lisp
(= a 12)
(= (b int) (+ a 1))
a                     ; 12
```

**`(def name (p1 ... pn) body+)`**
함수를 정의한다. 이름과 파라미터 모두 `(id T)` 형식으로 타입을 붙일 수 있다. 이름에 붙인 타입은 반환 타입이다. 본문 식들을 차례로 평가하고, 마지막 값을 반환한다. 재귀 호출이 가능하다.
```lisp
(def (sq int) ((n int)) (* n n))
(sq 7)                ; 49
```

**`(lambda (p1 ... pn) body+)`**
이름 없는 함수(클로저)를 만든다.
```lisp
((lambda (x y) (+ x y)) 1 2)    ; 3
```

**`(if c e1 e2)`**
`c`는 `bool`이어야 한다. `#t`이면 `e1`, `#f`이면 `e2`를 평가한다.

**`(cond (c1 e ...) (c2 e ...) ...)`**
조건 `ci`를 위에서부터 차례로 평가해서, 처음 `#t`가 나온 절의 식들을 실행하고 마지막 값을 반환한다. 맞는 절이 없으면 `void`. 기본 절로는 `#t`를 쓴다.
```lisp
(cond ((< x 0) "neg") ((== x 0) "zero") (#t "pos"))
```

**`(and e ...)`, `(or e ...)`**
피연산자는 모두 `bool`이어야 하며, 단락 평가(short-circuit)를 한다.

**`(quote e)`**
`e`를 평가하지 않고 그대로 반환한다.
```lisp
(quote (a b c))       ; (a b c)
```

### 3.4 내장 함수

| 함수 | 시그니처 | 의미 |
|------|----------|------|
| `+ - * / %` | `(int int) → int` | 정수 산술. `/`는 버림 나눗셈이며, 0으로 나누면 실행 오류 |
| `< > <= >=` | `(int int) → bool` | 정수 비교 |
| `== !=` | `(any any) → bool` | 구조적 동등성. 객체와 함수는 동일성으로 비교 |
| `not` | `(bool) → bool` | 논리 부정 |
| `list` | `(any ...) → list` | 리스트 생성 |
| `car` | `(list) → any` | 첫 원소 |
| `cdr` | `(list) → list` | 나머지 |
| `cons` | `(any list) → list` | 앞에 원소 추가 |
| `null` | `(list) → bool` | 빈 리스트인가 |
| `len` | `(list\|vec\|set\|str) → int` | 길이 |
| `print` | `(any ...) → void` | 인자를 공백으로 구분해 출력한 뒤 개행 |
| `read` | `() → any` | 표준 입력에서 한 줄을 읽음. 정수 모양이면 `int`, 아니면 `str` |

```lisp
(print "sum:" (+ 1 2))     ; sum: 3
(= n (read))               ; 입력 42 → n은 42
```

### 3.5 벡터와 집합

- **벡터**는 순서가 있는 가변 배열이다. 0부터 인덱스로 접근하며 제자리에서 수정된다.
- **집합**은 중복이 없는 불변 컬렉션이다. 원소는 처음 넣은 순서대로 유지되고 연산은 언제나 새 집합을 반환한다. 원소가 같은지는 `==`로 판단한다.

| 함수 | 시그니처 | 의미 |
|------|----------|------|
| `vec` | `(any ...) → vec` | 벡터 생성 (`[ ... ]`) |
| `nth` | `(vec int) → any` | i번째 원소. 범위를 벗어나면 실행 오류 |
| `setnth` | `(vec int any) → void` | i번째 원소를 바꿈 |
| `push` | `(vec any) → void` | 끝에 원소 추가 |
| `set` | `(any ...) → set` | 집합 생성 (`{ ... }`). 중복은 제거 |
| `has` | `(set any) → bool` | 원소 포함 여부 |
| `add` | `(set any) → set` | 원소를 추가한 새 집합 |
| `union` `inter` `diff` | `(set set) → set` | 합집합, 교집합, 차집합 |
| `elems` | `(vec\|set) → list` | 원소들을 리스트로 변환 |

```lisp
(= s {3 1 3 2})
s                     ; {3 1 2}
(add s 9)             ; {3 1 2 9}
s                     ; {3 1 2}   (불변)
```

### 3.6 클래스와 객체

**`(class Name [Parent] (f1 ... fn) (def ...) ...)`**
클래스를 정의한다.
- 필드는 `(id T)` 형식으로 타입을 붙일 수 있다.
- `Parent`를 주면 부모 클래스의 필드와 메서드를 상속한다.
- 메서드 본문에서는 필드를 변수처럼 읽을 수 있고, `self`는 그 객체 자신을 가리킨다.

**`(new Name e1 ... en)`**
객체를 만든다. 인자는 필드 순서대로 대입되며, 부모 필드가 먼저 온다.

**`(get obj f)`**
필드 `f`의 값을 반환한다.

**`(put obj f e)`**
필드 `f`의 값을 `e`로 바꾼다. 필드를 수정하는 방법은 이것 하나다. 메서드 안에서 `(= f e)`를 쓰면 필드가 바뀌지 않고, 같은 이름의 지역 변수가 새로 생긴다.

**`(send obj m e1 ... en)`**
메서드 `m`을 호출한다. 메서드는 객체의 실제 클래스에서부터 부모 쪽으로 찾아 올라간다(동적 디스패치). 그래서 자식 클래스에서 같은 이름으로 정의한 메서드가 우선한다(오버라이딩).

```lisp
(class Point ((x int) (y int))
  (def (norm2 int) () (+ (* x x) (* y y))))
(= p (new Point 3 4))
(send p norm2)        ; 25
(put p x 0)
(get p x)             ; 0
```

### 3.7 타입 시스템

**타입.** `int bool str sym list vec set fn any`, 그리고 클래스 이름이 타입이다. `void`는 결과에만 나오는 타입이며 표기할 수는 없다.

**점진적 타이핑.** 타입을 표기하지 않은 이름은 다음과 같이 정한다.
- 정의할 때 초기값에서 타입을 추론한다. 예: `(= x 3)`이면 `x : int`.
- 추론할 수 없으면 `any`가 된다. 예: 표기 없는 파라미터, `car`의 결과.

**호환성.** 타입 `T`의 값을 타입 `U`가 필요한 곳에 쓸 수 있는 경우는 다음 셋 중 하나다.
1. `T = U`인 경우
2. `T`나 `U`가 `any`인 경우
3. `T`가 `U`의 자식 클래스인 경우(서브타이핑)

**검사 규칙.** 타입 검사는 실행 전(의미 분석 단계)에 하며, 그 결과로 typed AST를 만든다.

| 형식 | 규칙 |
|------|------|
| `(= (x T) e)` | `e` ~ `T`. 이미 타입이 정해진 `x`를 다시 정의할 때도 같은 규칙 |
| 함수 호출 | 인자 개수가 일치하고, 각 인자 ~ 파라미터 타입. 결과는 반환 타입(없으면 본문에서 추론) |
| `if`, `cond`, `and`, `or`, `not` | 조건 ~ `bool`. 두 갈래의 타입이 같으면 그 타입, 다르면 `any` |
| `new` | 인자 개수 = 필드 개수, 각 인자 ~ 필드 타입 |
| `get`, `put`, `send` | 객체 타입이 클래스로 알려져 있으면 필드·메서드가 존재하는지, 인자 타입이 맞는지 검사. 객체 타입이 `any`면 실행 시간에 검사 |
| `def` 반환 타입 | 본문 마지막 식 ~ 반환 타입 |

`any`가 섞인 부분은 실행 시간에 내장 함수가 다시 검사한다. 예를 들어 `(+ 1 (car xs))`는 검사를 통과하지만, `car`가 문자열을 돌려주면 실행 오류가 난다.

---

## 4. 예제 프로그램

### 4.1 타입이 있는 재귀와 고차 함수

```lisp
(def (fact int) ((n int))
  (if (== n 0) 1 (* n (fact (- n 1)))))

(def map ((f fn) (xs list))
  (if (null xs) () (cons (f (car xs)) (map f (cdr xs)))))

(fact 10)
(map (lambda ((x int)) (* x x)) (list 1 2 3 4))
(fact "ten")
(= (n int) 5)
(= n #t)
```
```
3628800
(1 4 9 16)
type error: fact: argument 1 expects int, got str
type error: n: expects int, got bool
```

### 4.2 클래스, 상속, 동적 디스패치

```lisp
(class Account ((owner str) (balance int))
  (def deposit ((amt int)) (put self balance (+ balance amt)))
  (def (withdraw bool) ((amt int))
    (cond ((> amt balance) #f)
          (#t (put self balance (- balance amt)) #t)))
  (def describe () (print owner "has" balance)))

(class Savings Account ((rate int))
  (def addInterest () (put self balance (+ balance (/ (* balance rate) 100))))
  (def describe () (print owner "saves" balance "at" rate "%")))

(= a (new Account "kim" 100))
(= s (new Savings "lee" 1000 5))
(send a deposit 50)
(send a withdraw 500)
(send s addInterest)
(send a describe)
(send s describe)
(get s balance)
(new Account "park" "zero")
(send a fly)
```
```
#f
kim has 150
lee saves 1050 at 5 %
1050
type error: new Account: field balance expects int, got str
type error: Account has no method fly
```

### 4.3 벡터와 집합

```lisp
(= v [5 3 8 1])
(push v 9)
(setnth v 0 2)
v
(def sumv ((v vec) (i int))
  (if (== i (len v)) 0 (+ (nth v i) (sumv v (+ i 1)))))
(sumv v 0)
(nth v "0")

(= a {1 2 3 4 3 2})
(= b {3 4 5})
a
(union a b)
(inter a b)
(diff a b)
(has b 5)
(add b 6)
b
(elems a)
```
```
[2 3 8 1 9]
23
type error: nth: argument 2 expects int, got str
{1 2 3 4}
{1 2 3 4 5}
{3 4}
{1 2}
#t
{3 4 5 6}
{3 4 5}
(1 2 3 4)
```
