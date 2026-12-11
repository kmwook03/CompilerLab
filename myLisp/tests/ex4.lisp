; 클로저, 문자열, quote, 런타임에서의 gradual typing
(def adder ((n int)) (lambda ((x int)) (+ x n)))
(= add5 (adder 5))
(add5 10)
(quote (a b c))
'single' 
(def sign ((x int)) (cond ((< x 0) "neg") ((== x 0) "zero") (#t "pos")))
(print (sign -3) (sign 0) (sign 7))
(and #t (or #f (> 2 1)))
(and 1 #t)

; any 타입 값은 타입 검사를 통과하고, 사용될 때 검사된다
(= xs (list "a" 2))
(+ 1 (car xs))
(def (id int) (x) x)
(id (car xs))
(= (k int) 1)
(= k (car xs))
(/ 7 0)

; subtyping: Point가 필요한 곳에 P3를 쓸 수 있다
(class Point ((x int) (y int))
  (def (norm2 int) () (+ (* x x) (* y y))))
(class P3 Point ((z int))
  (def (norm2 int) () (+ (* x x) (+ (* y y) (* z z)))))
(def norm ((p Point)) (send p norm2))
(norm (new Point 3 4))
(norm (new P3 1 2 3))
(norm 5)
(new P3 1 2 3)
(= q (car (list (new Point 0 0))))
(send q fly)
