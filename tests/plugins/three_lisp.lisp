(defun describe-sum (primes sum)
  (format t "primes ~a~%sum of squares ~a, ~a~%" primes sum (if (evenp sum) "even" "odd")))
