#pragma once

#include <QString>

struct Exercise {
    int id = 0;
    QString name;
    QString shortDesc;
    QString howTo;
    double met = 0.0;
};
