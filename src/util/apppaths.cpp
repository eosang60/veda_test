#include "util/apppaths.h"

#ifndef VEDA_PROJECT_DIR
#define VEDA_PROJECT_DIR "."
#endif

namespace AppPaths {

QString projectDir() {
    return QStringLiteral(VEDA_PROJECT_DIR);
}

QString dataDir() {
    return projectDir() + "/data";
}

QString dbFilePath() {
    return dataDir() + "/veda.db";
}

}
