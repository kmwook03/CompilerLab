; 4.3 벡터와 집합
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
