#pragma once

#include "models/bodyrecord.h"

#include <QString>
#include <QVector>

namespace BodyService {

struct Result {
    bool ok = false;
    int id = 0;
    double bmi = 0.0;
    QString error;
};

// WHO adult BMI bands.
// <18.5 underweight; 18.5-24.9 normal; 25-29.9 overweight; >=30 obese.
QString bmiStatus(double bmi);
double computeBmi(double weightKg, double heightCm);

bool setHeight(int userId, double heightCm);
double getHeight(int userId);

Result addRecord(int userId, double weightKg);
QVector<BodyRecord> listRecords(int userId);  // chronological ascending
bool latestRecord(int userId, BodyRecord* out);

}
