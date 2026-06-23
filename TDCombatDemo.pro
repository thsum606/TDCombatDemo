QT += core gui widgets multimedia
QT += multimedia multimediawidgets

CONFIG += c++17

DESTDIR = bin
OBJECTS_DIR = build/obj
MOC_DIR = build/moc
RCC_DIR = build/rcc
UI_DIR = build/ui

SOURCES += \
    src/main.cpp \
    src/combat/combat_system.cpp \
    src/enemy/enemy_sample.cpp \
    src/status/status_effect.cpp \
    src/tower/tower.cpp \
    src/bullet/bullet.cpp \
    src/targeting/i_target_selector.cpp \
    src/targeting/i_target_provider.cpp \
    src/spatial/spatial_grid.cpp \
    src/ui/main_window.cpp \
    src/ui/tower_shop.cpp \
    src/ui/tower_info_panel.cpp \
    src/ui/SettingsDialog.cpp \
    src/audio/AudioManager.cpp

HEADERS += \
    src/core/combat_defines.h \
    src/combat/combat_system.h \
    src/enemy/enemy_sample.h \
    src/status/status_effect.h \
    src/tower/tower.h \
    src/bullet/bullet.h \
    src/targeting/i_target_selector.h \
    src/targeting/i_target_provider.h \
    src/spatial/spatial_grid.h \
    src/ui/main_window.h \
    src/ui/tower_shop.h \
    src/ui/tower_info_panel.h \
    src/ui/SettingsDialog.h \
    src/audio/AudioManager.h

INCLUDEPATH += \
    src \
    src/core \
    src/combat \
    src/enemy \
    src/status \
    src/tower \
    src/bullet \
    src/targeting \
    src/spatial \
    src/ui \
    src/audio

# RESOURCES += res.qrc

QMAKE_CXXFLAGS += -Wall
