#pragma once

#include <QString>

struct WorkoutSession {
    int id = 0;
    int userId = 0;
    int routineId = 0;  // 0 = none
    QString startedAt;  // ISO UTC
    QString endedAt;    // ISO UTC or empty
    double totalKg = 0.0;
    double totalKcal = 0.0;
};
