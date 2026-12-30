% the awkward cases: cut inside if-then-else, catch after exit, findall, retract, operators
t(1). t(2). t(3).
first(X) :- t(X), X > 1, !.
pick(X, R) :- ( X > 0 -> R = pos ; X < 0 -> R = neg ; R = zero ).
soft :- ( t(X), X > 1 -> writeln(found(X)) ; writeln(none) ).
nested(L) :- findall(X-Ys, (t(X), findall(Y, (t(Y), Y < X), Ys)), L).
guard(G) :- catch(G, E, (print(caught(E)), nl)).
inner :- catch(true, _, writeln(wrong)), throw(after).
loop(0) :- !.
loop(N) :- M is N - 1, loop(M).
:- dynamic seen/1.
note(X) :- seen(X), !.
note(X) :- assertz(seen(X)), writeln(new(X)).
run :-
    first(F), writeln(F),
    pick(5, A), pick(-5, B), pick(0, C), writeln([A,B,C]),
    soft,
    nested(N), writeln(N),
    guard(throw(x)), guard(inner),
    ( \+ t(9) -> writeln(no_nine) ; writeln(nine) ),
    forall(member(X, [a,b,a]), note(X)),
    findall(X, seen(X), Seen), writeln(Seen),
    retractall(seen(_)), findall(x, seen(_), Left), writeln(Left),
    loop(300000), writeln(looped),
    X1 = f(Y1, Z1, Y1), Y1 = 1, Z1 = "two", writeq(X1), nl,
    copy_term(g(V, W, V), Copy), Copy = g(1, 2, One), ( var(V), var(W) -> writeln(One-fresh) ; writeln(shared) ),
    length(Len, 3), Len = [p,q,r], writeln(Len),
    nth0(1, Len, E0), nth1(1, Len, E1), last(Len, La), reverse(Len, Rv), writeln([E0,E1,La,Rv]),
    delete([a,b,a,c], a, D), select(b, [a,b,c], Rest), writeln(D/Rest),
    sum_list([1,2,3], Sum), max_list([3,9,2], Max), writeln(Sum-Max),
    atom_codes(Atom, "xyz"), atom_length(Atom, AL), number_codes(Num, "42"), atom_number('3.5', AN), writeln([Atom,AL,Num,AN]),
    writeln(done).
ops :-
    T = (a:-b;c->d), writeq(T), nl,
    writeq([- - 1, -(-(1)), 1 - -1, 2*(3+4), (2*3)+4, f((a,b)), f((:-)), (-) - (-)]), nl,
    X = "a string", writeq(X), nl,
    writeq(['A', 'b c', [], ',', '|', 'it''s', '\n', {a,b}, '$VAR'(3)]), nl.
:- guard(run).
:- ops.
