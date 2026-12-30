"a bank of accounts: classes, inheritance and blocks"
Object subclass: Account [
    | balance |
    Account class >> new [ ^super new init ]
    init [ balance := 0 ]
    balance [ ^balance ]
    deposit: amount [ balance := balance + amount ]
    withdraw: amount [
        amount > balance ifTrue: [ ^self error: 'not enough money' ].
        balance := balance - amount
    ]
    printOn: aStream [ aStream nextPutAll: 'balance '; print: balance ]
]
Account subclass: Savings [
    addInterest [ self deposit: balance // 20 ]
]
| accounts |
accounts := OrderedCollection new.
accounts add: (Account new deposit: 100; yourself).
accounts add: (Savings new deposit: 1000; yourself).
accounts do: [ :each | each printNl ].
(accounts at: 2) addInterest.
(accounts inject: 0 into: [ :sum :each | sum + each balance ]) printNl.
([ (accounts at: 1) withdraw: 500 ] on: Error do: [ :e | e messageText ]) displayNl.
((accounts collect: [ :each | each balance ]) asSortedCollection: [ :a :b | a > b ]) printNl.
