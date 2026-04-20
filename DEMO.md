# Demo scenario — two-person practical evaluation

Target run time: ~5 minutes. Two users: user A (presenter) and user B (evaluator).

## 0. Preparation
- Run `./build/veda --selftest` once to confirm services pass. Expect `selftest: all passed`.
- Launch `./build/veda`.

## 1. Sign up and log in (user A)
- Click **Go to Sign up**.
- Fill login id `alice`, password `secret`, name `Alice`, height `170.0`.
- Click **Sign up**. Verify success message, return to login.
- Log in as `alice`.

## 2. Dashboard glance
- Greeting, today's day name, `Workout day 1!`.
- No routine selected yet → `Add a new routine` and `Select routine` buttons visible.

## 3. Build exercises
- Click **Manage exercises** → add three exercises:
  - `Squat` (MET 5.5)
  - `Bench Press` (MET 6.0)
  - `Push Up` (MET 3.8)
- Search by substring (e.g. `squ`) and confirm filtered result.
- Back to dashboard.

## 4. Create a routine
- Click **Add a new routine**.
- Name `Push Day`, day `Any`, Active.
- Click **Save routine**.
- Add two items via **Add item** using the exercise picker:
  - Bench Press  3 x 10 @ 60
  - Push Up      4 x 15 @ 0
- Use **Up** / **Down** to reorder.
- Back to dashboard.

## 5. Select today's routine
- Click **Select routine** → pick `Push Day` → OK.
- Status line now shows `Today's routine: Push Day`. Buttons change to View / Edit / Select.

## 6. View today and start a workout
- Click **View today's detailed routine**. Read-only dialog lists items in order.
- Click **Start workout from this routine**.
- App switches to Workout tab; elapsed timer advances.
- Click **Add set** → pick Bench Press → enter reps/weight → repeat for another set.
- Click **Stop workout** → summary line shows Total lifted kg, Estimated kcal, and Duration.

## 7. Body metrics
- Switch to **Body metrics** tab.
- Enter height if needed → **Save height**.
- Add two weight entries a few kg apart. BMI + status update.
- Confirm weight chart and BMI chart update.

## 8. Error-handling highlights (user B challenges)
- Try to sign up `alice` again → rejected with clear message.
- Try to log in with wrong password → rejected.
- Try to add weight `0` → rejected with range message.
- Try to start a second workout while one is active → rejected.
- Try to delete an exercise referenced by the routine or a logged set → rejected with reason.

## 9. Logout
- Click **Logout** → return to login page. End of demo.
