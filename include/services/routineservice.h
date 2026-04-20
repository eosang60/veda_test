#pragma once

#include "models/routine.h"
#include "models/routineitem.h"

#include <QString>
#include <QVector>

namespace RoutineService {

struct Result {
    bool ok = false;
    int id = 0;
    QString error;
};

Result createRoutine(int userId, const QString& name, int dayOfWeek, bool isActive);
Result updateRoutine(int id, const QString& name, int dayOfWeek, bool isActive);
Result deleteRoutine(int id);

QVector<Routine> listForUser(int userId);
bool getRoutine(int id, Routine* out);

Result addItem(int routineId, int exerciseId, int sets, int reps, double weightKg);
Result updateItem(int itemId, int sets, int reps, double weightKg);
Result removeItem(int itemId);
QVector<RoutineItem> listItems(int routineId);

Result moveItemUp(int itemId);
Result moveItemDown(int itemId);

}
