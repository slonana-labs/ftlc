;;; Symbolic differentiation. C++ builds the expressions; Lisp differentiates and prints them.
(defun make-sum (a b)
  (cond ((eql a 0) b)
        ((eql b 0) a)
        ((and (numberp a) (numberp b)) (+ a b))
        (t (list '+ a b))))

(defun make-product (a b)
  (cond ((or (eql a 0) (eql b 0)) 0)
        ((eql a 1) b)
        ((eql b 1) a)
        ((and (numberp a) (numberp b)) (* a b))
        (t (list '* a b))))

(defun deriv (e x)
  (cond ((numberp e) 0)
        ((symbolp e) (if (eq e x) 1 0))
        ((eq (first e) '+) (make-sum (deriv (second e) x) (deriv (third e) x)))
        ((eq (first e) '*) (make-sum (make-product (second e) (deriv (third e) x))
                                     (make-product (deriv (second e) x) (third e))))
        (t (error-unknown (first e)))))

(defun error-unknown (op)
  (format t "cannot differentiate ~a~%" op)
  0)

(defun infix (e)
  (if (consp e)
      (format nil "(~a ~a ~a)" (infix (second e)) (first e) (infix (third e)))
      (format nil "~a" e)))

(defun show-derivative (e)
  (format t "d/dx ~a = ~a~%" (infix e) (infix (deriv e 'x))))
