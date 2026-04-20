# Routine into Body VEDA

A small Qt5 Widgets desktop app for managing gym routines, logging workouts, and tracking body metrics. Built as a two-person practical evaluation project.

## Overview
- Sign up / log in with a login id + password + name + height.
- Dashboard shows today's day-of-week, current workout-day count, and the routine selected for today (if any).
- Build routines from a reusable exercise library, order their items, and pick one routine to follow today.
- Log a workout session tied to a routine, add sets (reps x weight), and see total kg lifted + estimated kcal.
- Record body weight over time and view weight / BMI charts.

## Tech stack
- C++17
- Qt 5.15 Widgets, Qt Sql, Qt Charts
- SQLite (via the Qt SQL QSQLITE driver)
- CMake + Ninja
- SHA-256 (10 000 iterations, per-user 16-byte salt) for password hashing

## Build and run

Requirements (Ubuntu 22.04):

```
sudo apt install cmake ninja-build qtbase5-dev libqt5sql5-sqlite libqt5charts5-dev pkg-config
```

Configure and build:

```
cmake -S . -B build -G Ninja
cmake --build build
```

Run:

```
./build/veda            # GUI (requires a display)
./build/veda --selftest # headless self-test of services and schema
```

The app writes its database to `data/veda.db` inside the project directory.

## Feature summary
- **Auth**: signup with height, login, logout, duplicate/invalid input rejected with user-facing messages.
- **Exercises**: create / update / delete, substring search, deletion refused when referenced by a routine or a logged set.
- **Routines**: per-user named routines with day-of-week, active flag, ordered items (sets / reps / weight). Reorder via Up / Down. Delete cascades to items.
- **Today's plan**: `daily_plans` selects one routine per user per calendar date. Dashboard uses the selected plan first; selecting again replaces the previous choice.
- **Workout sessions**: one active session per user, optional routine link, live elapsed timer, per-set logging. Stopping records total kg lifted and estimated kcal.
- **Body metrics**: height on the user record, weight records with computed BMI and a WHO status band (Underweight / Normal / Overweight / Obese). History shown as a table plus weight and BMI charts.

## DB schema summary
| Table | Purpose |
|---|---|
| `users` | login id, password hash + salt, name, height cm |
| `exercises` | unique name, short description, how-to, MET |
| `routines` | per-user named routines with day_of_week and is_active |
| `routine_items` | items inside a routine (position, sets, reps, weight), cascades on routine delete |
| `workout_sessions` | per-user sessions with optional routine link, started_at / ended_at, totals |
| `workout_sets` | per-session logged sets (set_no, reps, weight), cascades on session delete |
| `body_records` | per-user weight history with computed BMI |
| `daily_plans` | per-user routine choice per plan_date (UNIQUE user_id + plan_date) |

## Calculations
- BMI = weight_kg / (height_cm / 100)^2
- Total lifted (kg) = sum(weight_kg * reps) over workout_sets of a session
- Estimated kcal = avg(MET) * body_weight_kg * duration_hours (latest body record, fallback 70 kg)
- Workout day N = finished sessions count + 1

## Known limitations
- Practice / evaluation scope, not hardened for production.
- Single desktop process; no multi-user concurrency safeguards beyond SQLite defaults.
- Timestamps stored at 1-second resolution (ISO UTC); very short sessions may round to 0 seconds and 0 kcal.
- Kcal is an approximation from MET; not a medical figure.
- Charts require a running display; headless mode uses `--selftest` against an in-memory database.
