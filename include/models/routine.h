#pragma once

#include <QString>

struct Routine {
    int id = 0;
    int userId = 0;
    QString name;
    int dayOfWeek = 0;  // 0 = none; 1..7 = Mon..Sun
    bool isActive = true;
    QString createdAt;
};
