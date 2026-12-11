Term Project: My Lisp

                                                          Name 202255521 김민욱
                                                          Date 2026.12.19


1. SYNOPSIS

flex와 bison으로 만든 LISP 인터프리터입니다.

추가된 기능:
  (1) gradual typing: 선택적인 (id T) type annotation, annotation이 없는
      이름의 타입 추론, 클래스 간 subtyping, 그리고 각 top-level form을 실행하기
      전의 정적 검사를 지원합니다. any 타입 값은 런타임에 다시 검사합니다.
  (2) 클래스: 필드, 메서드, 단일 상속, self, 동적 디스패치를 지원합니다
      (class, new, get, put, send).
  (3) 복합 데이터: 변경 가능한 벡터 [ ... ]와 변경 불가능한 집합 { ... }.

이 밖에 Boolean literals(#t/#f), Conditional structures(if/cond/and/or), lambda 클로저, 
따옴표로 감싸진 문자열, Input/Output 함수(print/read)를 제공합니다.
전체 언어 정의는 grammar/language.txt에 있습니다.

처리 과정:
  소스 -> flex (토큰) -> bison (일반화 리스트 형태의 AST)
       -> check.c (typed AST) -> eval.c (값) -> 출력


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

    ./mylisp ex1.lisp      # 파일 실행
    ./mylisp -t ex1.lisp   # 각 top-level form의 typed AST도 출력 (';'로 시작하는 줄)
    ./mylisp               # 표준 입력에서 프로그램을 읽음

예시 :

    $ ./mylisp ex1.lisp
    #f
    kim has 150
    lee saves 1050 at 5 %
    1050
    type error: new Account: field balance expects int, got str
    type error: Account has no method fly


5. REMARKS

  - 모든 top-level form은 타입 검사를 거친 뒤 평가됩니다. "type error:"가 나면
    그 top-level form을 건너뛰고, "error:"(실행 시간 오류)가 나면 그 top-level
    form의 실행을 멈춥니다. 어느 쪽이든 다음 top-level form부터 실행을
    계속합니다. 구문 오류는 프로그램 전체를 멈춥니다.
  - 타입을 표기한 이름, 매개변수, 필드, 반환 타입은 실행 시간에 다시 검사하므로,
    any 값이 타입이 정해진 자리에 몰래 들어갈 수 없습니다.
  - 아직 정의되지 않은 이름은 검사할 때 any 타입으로 보기 때문에 top-level
    함수끼리 상호 재귀를 할 수 있습니다. 정의되지 않은 이름은 평가할 때 오류로
    보고합니다.
  - read는 표준 입력에서 읽으므로, read를 쓰는 프로그램은 파일 인자로 넘겨
    실행해야 합니다.
  - parse.y의 top-level 규칙은 Program -> Program Exp입니다. 각 top-level form이
    파싱되는 즉시 실행되도록 왼쪽 재귀로 작성했으며, 문법의 Program -> Sexps와
    같은 언어를 받아들입니다.
  - 메모리는 해제하지 않습니다 (GC 없음). 짧은 프로그램에는 문제가 없습니다.
