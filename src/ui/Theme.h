#pragma once

#include <QColor>
#include <QString>

namespace General::Theme {

enum class Mode {
    Dark,
    Light
};

QString styleSheet(Mode mode);
QColor mapOceanColor(Mode mode);
QColor mapBorderColor(Mode mode);
QColor chartBackground(Mode mode);
QColor chartGridColor(Mode mode);
QColor chartTextColor(Mode mode);

} // namespace General::Theme
