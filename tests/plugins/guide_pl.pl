% who can reach whom, and by which route
edge(home, station, 4).
edge(home, park, 2).
edge(park, station, 1).
edge(station, office, 5).
edge(park, office, 9).

route(From, To, Route, Cost) :- walk(From, To, [From], Rev, Cost), reverse(Rev, Route).

walk(To, To, Seen, Seen, 0).
walk(From, To, Seen, Route, Cost) :-
    edge(From, Next, C),
    \+ member(Next, Seen),
    walk(Next, To, [Next|Seen], Route, Rest),
    Cost is C + Rest.

cheapest(From, To) :-
    findall(C-R, route(From, To, R, C), All),
    msort(All, [Cost-Route|_]),
    format("~w -> ~w: ~w, cost ~d~n", [From, To, Route, Cost]).

:- cheapest(home, office).
:- forall(route(home, office, R, C), (write(C-R), nl)).
