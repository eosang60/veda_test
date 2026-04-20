cmake_minimum_required(VERSION 3.16)
project(veda_routine_manager VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql Charts)

set(VEDA_HEADERS
    include/mainwindow.h
    include/session.h
    include/pages/loginpage.h
    include/pages/signuppage.h
    include/pages/dashboardpage.h
    include/pages/exercisepage.h
    include/pages/routinepage.h
    include/pages/bodyworkoutpage.h
    include/widgets/bodymetricswidget.h
    include/widgets/workoutsessionwidget.h
    include/dialogs/exerciseeditdialog.h
    include/dialogs/exercisepickerdialog.h
    include/dialogs/routineitemdialog.h
    include/dialogs/routinedetaildialog.h
    include/dialogs/selectroutinedialog.h
    include/models/exercise.h
    include/models/routine.h
    include/models/routineitem.h
    include/models/workoutsession.h
    include/models/workoutset.h
    include/models/bodyrecord.h
    include/models/dailyplan.h
    include/services/authservice.h
    include/services/exerciseservice.h
    include/services/routineservice.h
    include/services/bodyservice.h
    include/services/workoutservice.h
    include/services/dailyplanservice.h
    include/util/apppaths.h
    include/util/passwordhash.h
    db/databasemanager.h
)

set(VEDA_SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/session.cpp
    src/pages/loginpage.cpp
    src/pages/signuppage.cpp
    src/pages/dashboardpage.cpp
    src/pages/exercisepage.cpp
    src/pages/routinepage.cpp
    src/pages/bodyworkoutpage.cpp
    src/widgets/bodymetricswidget.cpp
    src/widgets/workoutsessionwidget.cpp
    src/dialogs/exerciseeditdialog.cpp
    src/dialogs/exercisepickerdialog.cpp
    src/dialogs/routineitemdialog.cpp
    src/dialogs/routinedetaildialog.cpp
    src/dialogs/selectroutinedialog.cpp
    src/services/authservice.cpp
    src/services/exerciseservice.cpp
    src/services/routineservice.cpp
    src/services/bodyservice.cpp
    src/services/workoutservice.cpp
    src/services/dailyplanservice.cpp
    src/util/apppaths.cpp
    src/util/passwordhash.cpp
    db/databasemanager.cpp
)

add_executable(veda ${VEDA_SOURCES} ${VEDA_HEADERS})

target_include_directories(veda PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/db
)

target_link_libraries(veda PRIVATE Qt6::Widgets Qt6::Sql Qt6::Charts)

target_compile_definitions(veda PRIVATE
    VEDA_PROJECT_DIR="${CMAKE_SOURCE_DIR}"
)
