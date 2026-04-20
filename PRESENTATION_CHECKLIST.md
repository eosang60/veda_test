# Presentation checklist

Tick each item during the two-person evaluation. Demo-driver + evaluator.

## Auth
- [ ] Sign up succeeds with a new login id.
- [ ] Sign up rejects duplicate login id.
- [ ] Sign up rejects empty fields and out-of-range height.
- [ ] Login succeeds with correct credentials.
- [ ] Login rejects unknown user and wrong password.

## Dashboard
- [ ] Greeting with user name.
- [ ] `Today is <day>.` shows the correct weekday.
- [ ] `Workout day N!` increments across finished sessions.
- [ ] Today's routine line updates when a plan is selected.

## Routine selection for today
- [ ] `Select routine` dialog lists only active routines.
- [ ] Selecting a routine shows it on the dashboard.
- [ ] Selecting again replaces the previous choice (no duplicate error).
- [ ] With no plan, dashboard shows `Add a new routine` + `Select routine`.

## Exercise library
- [ ] Add a new exercise with valid fields.
- [ ] Duplicate exercise name rejected.
- [ ] Invalid MET rejected.
- [ ] Substring search returns the matching rows only.
- [ ] Delete rejected when the exercise is used by a routine or a logged set.

## Routine create / edit / reorder
- [ ] Create new routine with day-of-week and active flag.
- [ ] Empty routine name rejected.
- [ ] Add / edit / remove items via picker and item dialog.
- [ ] Up / Down reorders the item list.
- [ ] Delete routine cascades to items.

## Start / stop workout
- [ ] Start via dashboard → View today → `Start workout from this routine` links session to routine.
- [ ] Start via Workout tab works with `(none)` or any routine.
- [ ] Second start while active is rejected.
- [ ] Stop persists ended_at, totals; active session flag clears.
- [ ] Add set / Remove set updates the sets table.

## Totals
- [ ] Running total kg updates while logging sets.
- [ ] Summary after Stop shows `Total lifted`, `Estimated kcal`, `Duration`.
- [ ] Kcal is zero for sub-second sessions (documented edge).

## Body metrics + charts
- [ ] Save height with valid value; invalid height rejected.
- [ ] Add weight within 20–500 kg; invalid weight rejected.
- [ ] BMI value and status band update.
- [ ] Weight chart and BMI chart render and update after new records.

## Exit
- [ ] Logout returns to login page.
- [ ] App exits cleanly; `data/veda.db` persists.
