"A price-time order book. C++ sends it orders and reads the fills."
Object subclass: Order [
    | id price size |
    Order class >> id: i price: p size: s [ ^self new setId: i price: p size: s ]
    setId: i price: p size: s [ id := i. price := p. size := s ]
    id [ ^id ]
    price [ ^price ]
    size [ ^size ]
    fill: n [ size := size - n ]
]
Object subclass: Book [
    | bids asks fills |
    Book class >> new [ ^super new init ]
    init [
        bids := OrderedCollection new.
        asks := OrderedCollection new.
        fills := OrderedCollection new
    ]
    buy: order [ self match: order against: asks or: bids ]
    sell: order [ self match: order against: bids or: asks ]
    crosses: taker with: maker against: side [
        side == asks ifTrue: [ ^taker price >= maker price ].
        ^taker price <= maker price
    ]
    match: taker against: other or: own [
        [ taker size > 0 and: [ other notEmpty and: [ self crosses: taker with: other first against: other ] ] ]
            whileTrue: [ | maker traded |
                maker := other first.
                traded := taker size min: maker size.
                taker fill: traded.
                maker fill: traded.
                fills add: (Array with: maker id with: maker price with: traded).
                maker size = 0 ifTrue: [ other removeFirst ] ].
        taker size > 0 ifTrue: [ self rest: taker in: own ]
    ]
    "keep a side ordered best price first; equal prices stay in arrival order"
    rest: order in: side [
        | at better |
        better := [ :a :b | side == bids ifTrue: [ a > b ] ifFalse: [ a < b ] ].
        at := 1.
        [ at <= side size and: [ (better value: order price value: (side at: at) price) not ] ] whileTrue: [ at := at + 1 ].
        side add: order.
        side size to: at + 1 by: -1 do: [ :k | side at: k put: (side at: k - 1) ].
        side at: at put: order
    ]
    fills [ ^fills ]
    best: side [ ^side isEmpty ifTrue: [ 0 ] ifFalse: [ side first price ] ]
    bestBid [ ^self best: bids ]
    bestAsk [ ^self best: asks ]
]
