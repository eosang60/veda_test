#pragma once

#include <QDate>
#include <QString>

struct DailyPlan {
    int id = 0;
    int userId = 0;
    QDate planDate;
    int routineId = 0;
};
