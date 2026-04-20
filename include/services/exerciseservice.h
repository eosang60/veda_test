#pragma once

#include "models/exercise.h"

#include <QString>
#include <QVector>

namespace ExerciseService {

struct Result {
    bool ok = false;
    int id = 0;
    QString error;
};

Result create(const QString& name, const QString& shortDesc, const QString& howTo, double met);
Result update(int id, const QString& name, const QString& shortDesc, const QString& howTo, double met);
Result remove(int id);

bool findById(int id, Exercise* out);
bool findByName(const QString& name, Exercise* out);

QVector<Exercise> search(const QString& query);
QVector<Exercise> listAll();

}
