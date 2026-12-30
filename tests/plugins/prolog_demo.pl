% A tour: facts and rules, backtracking, cut, lists, arithmetic, errors.
parent(tom, bob).
parent(tom, liz).
parent(bob, ann).
parent(bob, pat).
parent(pat, jim).

ancestor(A, D) :- parent(A, D).
ancestor(A, D) :- parent(A, C), ancestor(C, D).

queens(N, Qs) :- numlist(1, N, Ns), permutation(Ns, Qs), safe(Qs).
safe([]).
safe([Q|Qs]) :- no_attack(Q, Qs, 1), safe(Qs).
no_attack(_, [], _).
no_attack(Q, [Q1|Qs], D) :- Q =\= Q1 + D, Q =\= Q1 - D, D1 is D + 1, no_attack(Q, Qs, D1).

qsort([], []).
qsort([P|Xs], Sorted) :-
    split(Xs, P, Low, High),
    qsort(Low, SL), qsort(High, SH),
    append(SL, [P|SH], Sorted).
split([], _, [], []).
split([X|Xs], P, [X|L], H) :- X =< P, !, split(Xs, P, L, H).
split([X|Xs], P, L, [X|H]) :- split(Xs, P, L, H).

classify(N, negative) :- N < 0, !.
classify(0, zero) :- !.
classify(_, positive).

main :-
    findall(D, ancestor(tom, D), Ds), writeln(Ds),
    queens(6, Qs), writeln(Qs),
    findall(S, queens(5, S), All), length(All, Count), format("~d solutions for 5 queens~n", [Count]),
    qsort([3,1,4,1,5,9,2,6], Sorted), writeln(Sorted),
    maplist(classify, [-2, 0, 7], Cs), writeln(Cs),
    X is 7 / 2, Y is 7 // 2, Z is -7 mod 2, W is 2 ** 10, writeln([X, Y, Z, W]),
    more.
more :-
    catch(Q is 1 / 0, error(E, _), (write(caught(E)), nl)),
    ( var(Q) -> writeln(unbound) ; writeln(Q) ),
    catch(throw(oops(1)), oops(K), format("oops ~w~n", [K])),
    atom_codes(hello, Cs), writeq(Cs), nl,
    atom_concat(Pre, fix, suffix), writeln(Pre),
    forall(member(C, [a,b]), (write(C), nl)),
    T =.. [point, 1, 2], functor(T, Name, Arity), writeln(Name/Arity),
    writeq(f('A b', [x|y], "s", -(1), - (-(a)), 1-2-3, 1-(2-3), (a:-b,c), {d}, 'hello'(world), [], 2.5, -3)), nl,
    print([1.0e10, 1.5e-7, 100.0]), nl,
    assertz(count(0)), bump, bump, bump, count(Final), writeln(Final),
    between(1, 3, I), write(I), write(' '), fail.
more :- nl, atomic_list_concat([a,b,c], '-', J), writeln(J),
    msort([b, 1, f(x), "z", 2.0, a, 2], M), writeq(M), nl,
    format("~a|~4f|~2d|~q~n", [abc, 3.14159, 12345, 'X y']),
    count_up(0, 1000000).
bump :- retract(count(N)), M is N + 1, assertz(count(M)).
count_up(N, N) :- !, writeln(counted(N)).
count_up(I, N) :- J is I + 1, count_up(J, N).

:- initialization(main).
