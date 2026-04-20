#pragma once

#include "models/workoutsession.h"
#include "models/workoutset.h"

#include <QString>
#include <QVector>

namespace WorkoutService {

struct Result {
    bool ok = false;
    int id = 0;
    QString error;
};

struct StopResult {
    bool ok = false;
    double totalKg = 0.0;
    double totalKcal = 0.0;
    double durationSeconds = 0.0;
    QString error;
};

// Total lifted kg = sum over logged sets of (weight_kg * reps).
double totalLiftedKg(int sessionId);

// Kcal estimate:
//   kcal = avgMet * bodyWeightKg * durationHours
//   avgMet = mean of MET values across all logged sets (each set contributes equally).
//   bodyWeightKg = user's latest body_records.weight_kg (fallback 70.0 if no record).
//   durationHours = (endedAt - startedAt) / 3600.
// Intentionally coarse; labelled as estimate in the UI.
double estimateKcal(int sessionId);

// Returns the active session id for the user, or 0 if none.
int activeSessionId(int userId);

Result startSession(int userId, int routineIdOrZero);
StopResult stopSession(int sessionId);
bool getSession(int sessionId, WorkoutSession* out);

Result addSet(int sessionId, int exerciseId, int reps, double weightKg);
Result removeSet(int setId);
QVector<WorkoutSet> listSets(int sessionId);

}
