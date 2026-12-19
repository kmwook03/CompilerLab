; 타입이 있는 재귀와 고차 함수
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
