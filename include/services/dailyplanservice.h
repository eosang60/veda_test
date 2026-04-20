#pragma once

#include "models/dailyplan.h"

#include <QDate>
#include <QString>

namespace DailyPlanService {

struct Result {
    bool ok = false;
    int id = 0;
    QString error;
};

// Selects `routineId` for `planDate`. Replaces any existing plan for the same date.
Result selectForDate(int userId, const QDate& planDate, int routineId);

// Clears the plan for that date (no-op if none).
Result clearForDate(int userId, const QDate& planDate);

// Returns true and fills out if a plan exists for that date.
bool getForDate(int userId, const QDate& planDate, DailyPlan* out);

// Convenience: returns routine id selected for today, or 0 if none.
int routineIdForDate(int userId, const QDate& planDate);

} // namespace DailyPlanService
