"non-local return, closures, cascades, ensure, super chains"
Object subclass: Finder [
    firstOver: n in: c [ c do: [ :x | x > n ifTrue: [ ^x ] ]. ^nil ]
    deep: n [ n = 0 ifTrue: [ ^self escape ]. self deep: n - 1. ^'fell through' ]
    escape [ ^'escaped' ]

    pick: c [ c do: [ :x | x = 3 ifTrue: [ ^x * 100 ] ]. ^-1 ]
]
Object subclass: Counter [
    | n |
    Counter class >> new [ ^super new init ]
    init [ n := 0 ]
    bump [ n := n + 1 ]
    n [ ^n ]
    maker [ ^[ self bump. n ] ]
]
| f c b adders out x |
f := Finder new.
(f firstOver: 3 in: #(1 5 2 9)) printNl.
(f firstOver: 30 in: #(1 5)) printNl.
(f deep: 3) printNl.
(f pick: #(1 2 3 4)) printNl.
c := Counter new.
b := c maker.
b value; value.
c n printNl.
adders := OrderedCollection new.
1 to: 3 do: [ :i | adders add: [ :k | k + i ] ].
adders do: [ :add | (add value: 10) printNl ].
x := [ :a :b :d | a + b + d ] value: 1 value: 2 value: 3.
x printNl.
out := [ 42 ] ensure: [ 'cleanup' displayNl ].
out printNl.
(c bump; bump; n) printNl.
((1 to: 10 by: 3) asOrderedCollection) printNl.
(1 to: 10 by: 3) printNl. (5 to: 1 by: -1) printNl. (1 to: 0) printNl. (1 to: 3) printNl.
OrderedCollection new printNl.
(#(1 2 3) , #(4)) printNl. (#(1 2 3 4) copyFrom: 2 to: 3) printNl. (#(3 1 2) reverse) printNl.
(3 max: 9) printNl. (48 gcd: 18) printNl. (2 raisedTo: 20) printNl. (-5) abs printNl.
2.5 printNl. 100.0 printNl. (7.5 truncated) printNl. (3 + 0.5) printNl.
nil isNil printNl. (nil ifNil: [ 'was nil' ]) displayNl. (3 ifNotNil: [ :v | v + 1 ]) printNl.
