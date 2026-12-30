% Who may do what. The rules live here; the users and requests come from C++.
:- dynamic member_of/2.
:- dynamic suspended/1.

includes(admin, operator).
includes(operator, viewer).

permits(viewer, read).
permits(operator, restart).
permits(admin, deploy).

% a role carries everything the roles it includes can do
reaches(Role, Role).
reaches(Role, Lower) :- includes(Role, Mid), reaches(Mid, Lower).

role(User, Role) :- member_of(User, Base), reaches(Base, Role).

allowed(User, Action) :-
    role(User, Role),
    permits(Role, Action),
    \+ suspended(User).

reason(User, _, 'account is suspended') :- suspended(User), !.
reason(User, Action, via(Role)) :- role(User, Role), permits(Role, Action), !.
reason(_, Action, needs(Role)) :- permits(Role, Action), !.
reason(_, _, 'no such action').
