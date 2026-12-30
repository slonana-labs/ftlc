"A tour: classes, inheritance, blocks, collections, errors."
Object subclass: Account [
    | owner balance history |
    Account class >> owner: name [ ^self new setOwner: name ]
    setOwner: name [ owner := name. balance := 0. history := OrderedCollection new ]
    owner [ ^owner ]
    balance [ ^balance ]
    deposit: n [ balance := balance + n. history add: n ]
    withdraw: n [ n > balance ifTrue: [ ^false ]. self deposit: n negated. ^true ]
    history [ ^history ]
    printOn: s [ s nextPutAll: owner; nextPutAll: ': '; print: balance ]
]
Account subclass: Savings [
    addInterest [ self deposit: balance // 10 ]
    withdraw: n [ n > 100 ifTrue: [ ^false ]. ^super withdraw: n ]
    printOn: s [ s nextPutAll: 'savings of '. super printOn: s ]
]
Object subclass: Shape [
    describe [ ^self name, ' with area ', self area printString ]
    largerThan: other [ ^self area > other area ]
]
Shape subclass: Square [ | side | side: s [ side := s ] area [ ^side squared ] name [ ^'square' ] ]
Shape subclass: Rect [ | w h | w: x h: y [ w := x. h := y ] area [ ^w * h ] name [ ^'rectangle' ] ]

| a s shapes total d fib counter words i first |
a := Account owner: 'Ada'.
a deposit: 500; deposit: 20.
(a withdraw: 1000) printNl.
(a withdraw: 20) printNl.
a printNl.
a history printNl.

s := Savings owner: 'Alan'.
s deposit: 300.
s addInterest.
(s withdraw: 200) printNl.
(s withdraw: 50) printNl.
s printNl.
s balance printNl.

shapes := OrderedCollection new.
shapes add: (Square new side: 3; yourself); add: (Rect new w: 2 h: 7; yourself).
shapes do: [ :each | each describe displayNl ].
((shapes at: 2) largerThan: (shapes at: 1)) printNl.
total := shapes inject: 0 into: [ :acc :each | acc + each area ].
total printNl.

((1 to: 10) select: [ :n | n even ]) printNl.
((1 to: 5) collect: [ :n | n * n ]) printNl.
(#(5 3 9 1) asSortedCollection: [ :x :y | x > y ]) printNl.
(1 to: 100) asOrderedCollection size printNl.

d := Dictionary new.
words := 'the cat the dog the end' substrings: ' '.
words do: [ :w | d at: w put: (d at: w ifAbsent: [ 0 ]) + 1 ].
d keys asSortedCollection do: [ :k | Transcript show: k; show: ' '; showCr: (d at: k) printString ].

fib := nil.
fib := [ :n | n < 2 ifTrue: [ n ] ifFalse: [ (fib value: n - 1) + (fib value: n - 2) ] ].
(fib value: 20) printNl.

counter := 0.
1 to: 1000000 do: [ :n | counter := counter + (n \\ 7) ].
counter printNl.
i := 0.
[ i < 5 ] whileTrue: [ i := i + 1 ].
i printNl.
3 timesRepeat: [ Transcript show: 'hip ' ]. Transcript cr.
first := #(1 4 9 16) detect: [ :n | n > 5 ] ifNone: [ 0 ].
first printNl.
([ 1 // 0 ] on: ZeroDivide do: [ :e | 'caught' ]) displayNl.
([ a error: 'boom' ] on: Error do: [ :e | e messageText ]) displayNl.
17 printNl; printNl.
(-7 // 2) printNl. (-7 \\ 2) printNl. (-7 rem: 2) printNl.
(7 / 2 asFloat) printNl. 100 sqrt printNl. 10 factorial printNl.
(3 printString: 2) displayNl.
#(1 #(2 'it''s') #foo $b true nil -3) printNl.
'abc' reverse printNl. ('abc' at: 2) printNl. ('abc' , 'def') size printNl.
(a isKindOf: Account) printNl. s class printNl. a printString size printNl.
