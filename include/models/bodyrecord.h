#pragma once

#include <QString>

struct BodyRecord {
    int id = 0;
    int userId = 0;
    QString recordedAt;  // ISO UTC
    double weightKg = 0.0;
    double bmi = 0.0;
};
