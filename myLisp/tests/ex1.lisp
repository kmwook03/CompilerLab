; 4.1 타입이 있는 재귀와 고차 함수
(def (fact int) ((n int))
  (if (== n 0) 1 (* n (fact (- n 1)))))

(def map ((f fn) (xs list))
  (if (null xs) () (cons (f (car xs)) (map f (cdr xs)))))

(fact 10)
(map (lambda ((x int)) (* x x)) (list 1 2 3 4))
(fact "ten")
(= (n int) 5)
(= n #t)
