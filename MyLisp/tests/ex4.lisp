; 클로저, 문자열, quote, 런타임에서의 gradual typing
(def clamp ((lo int) (hi int))
  (lambda ((x int)) (cond ((< x lo) lo) ((> x hi) hi) (#t x))))
(= pct (clamp 0 100))
(pct 150)
(quote (a b c))
'single' 
(def grade ((s int)) (cond ((>= s 90) "A") ((>= s 70) "B") (#t "C")))
(print (grade 95) (grade 70) (grade 12))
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

; subtyping: Box가 필요한 곳에 Cube를 쓸 수 있다
(class Box ((w int) (h int))
  (def (area int) () (* w h)))
(class Cube Box ((d int))
  (def (area int) () (* 2 (+ (* w h) (+ (* h d) (* w d))))))
(def paint ((b Box)) (send b area))
(paint (new Box 3 4))
(paint (new Cube 1 2 3))
(paint 5)
(new Cube 1 2 3)
(= q (car (list (new Box 0 0))))
(send q roll)
