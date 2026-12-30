;;; second review; the expected output is SBCL's
(let ((h (make-hash-table :test 'equal)))
  (setf (gethash "k" h) 1)
  (format t "~a~%" (gethash "k" h)))
(format t "~a ~a~%" (rem (* -2147483648 4294967296) -1) (mod 7 -1))
(let ((v (make-hash-table)) (i 0))
  (push (incf i) (gethash i v))
  (format t "~a~%" (gethash 1 v)))
