| s |
s := nil.
s := #(1 2 3) asSortedCollection: [ :a :b | s isNil ifFalse: [ s removeFirst ]. a < b ].
s := s yourself.
s add: 4.
