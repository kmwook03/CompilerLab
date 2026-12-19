Term Project: MyLisp

                                                          Name 202255521 김민욱
                                                          Date 2026.12.19


1. SYNOPSIS

flex와 bison으로 만든 LISP 인터프리터입니다. 이름은 MyLisp으로 지었습니다.

구현 기능:
  (1) gradual typing: 선택적인 (id T) type annotation, annotation이 없는
      이름의 타입 추론, 클래스 간 subtyping, 그리고 각 top-level form을 실행하기
      전의 정적 검사를 지원합니다. any 타입 값은 런타임에 다시 검사합니다.
  (2) 클래스: 필드, 메서드, 단일 상속, self, 동적 디스패치를 지원합니다
      (class, new, get, put, send).
  (3) 복합 데이터: 변경 가능한 벡터 [ ... ]와 변경 불가능한 집합 { ... }.
  (4) Boolean literals(#t/#f)
  (5) Conditional structures(if/cond/and/or)
  (6) lambda 클로저
  (7) 따옴표로 감싸진 문자열
  (8) Input/Output 함수(read/print)

전체 언어 정의는 grammar/language.txt에 있습니다.

2. FILES

  token.l
      flex 입력: 키워드, 식별자, 정수, 불리언, 문자열, 주석
  parse.y
      bison 입력: S-expression CFG. [...]는 (vec ...)로, {...}는 (set ...)로 변환
  data.h, data.c
      tagged value/AST 노드인 Data. 생성자, 환경, 동등성 비교, 출력
  check.h, check.c
      의미 분석: 타입 검사를 하며 각 노드의 타입을 ->ty에 기록 (typed AST)
  eval.h, eval.c
      평가기, 메서드 디스패치, 내장 함수
  main.h, main.c
      top-level form마다 검사 -> 평가 -> 출력을 반복하는 루프, 오류 복구
  tests/*.lisp
      예제 프로그램. tests/*.out에 기대 출력이 있음
  grammar/language.txt
      언어 설계: 어휘 구조, 문법, 의미


3. HOW TO BUILD

필요한 도구: gcc, make, flex, bison

  - MSYS2:       pacman -S gcc make flex bison
  - Ubuntu/WSL:  sudo apt install gcc make flex bison

    make          # ./mylisp 빌드 (MSYS2에서는 mylisp.exe)
    make clean


4. HOW TO EXECUTE

    ./mylisp tests/ex1.lisp      # 파일 실행
    ./mylisp -t tests/ex1.lisp   # 각 top-level form의 typed AST도 출력
    ./mylisp                     # 표준 입력에서 프로그램을 읽음

테스트 코드(ex1) :
    ; 4.1 타입이 있는 재귀와 고차 함수
    (def (digits int) ((n int))
      (if (< n 10) n (+ (% n 10) (digits (/ n 10)))))

    (def (root int) ((n int))
      (if (< n 10) n (root (digits n))))

    (def keep ((p fn) (xs list))
      (cond ((null xs) ())
            ((p (car xs)) (cons (car xs) (keep p (cdr xs))))
            (#t (keep p (cdr xs)))))

    (root 987654321)
    (keep (lambda ((x int)) (== (root x) 7)) (list 16 23 43 52 61 99))
    (root "nine")
    (= (lucky int) 7)
    (= lucky #t)

예시 출력:
    $ ./mylisp tests/ex1.lisp
    9
    (16 43 52 61)
    type error: root: argument 1 expects int, got str
    type error: lucky: expects int, got bool


5. REMARKS
  (1) 오류 처리 및 실행 흐름
    - 모든 top-level form은 타입 검사를 거친 뒤 평가됩니다. "type error:"가 발생
      하면 해당 form을 건너뛰고, 런타임 오류(error:)가 발생하면 그 form 실행만 중단
      한 뒤 다음 top-level form부터 실행을 이어갑니다. 단, 구문 오류(Syntax error)
      가 발생하면 프로그램 전체가 즉시 종료됩니다.
  (2) 런타임 타입 검증
    - 타입이 명시된 변수, 매개변수, 필드, 반환값은 실행 시간에 타입을 다시 검사합니다.
      따라서 any 타입 값이 구체적으로 타입이 지정된 위치에 잘못 대입되는 것을 방지할 수
      있습니다.
  (3) 상호 재귀
    - 아직 정의되지 않은 식별자는 타입 검사 단계에서 any 타입으로 간주하므로, top-level
      함수끼리 상호 재귀(mutual recursion)를 할 수 있습니다. 실제로 정의되지 않은 식별자를
      참조하면 평가 단계에서 오류로 보고합니다.
  (4) read 함수 실행 방식
    - read는 표준 입력에서 데이터를 읽어 오므로, read를 사용하는 프로그램은 소스 코드를 파일
      인자로 전달하여 실행해야 합니다.
  (5) 파싱 및 실행 구조
    - parse.y의 top-level 규칙은 Program -> Program Exp입니다. 각 top-level form이
      파싱되는 즉시 실행되도록 좌재귀(left recursion) 형태로 작성했습니다.
  (6) 메모리 관리
    - 짧은 테스트 프로그램을 실행하는 데에는 무리가 없다고 판단하여 별도의 가비지 컬렉션(GC)은
      구현하지 않았습니다.
