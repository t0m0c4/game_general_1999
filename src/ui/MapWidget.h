#pragma once

#include "Theme.h"
#include "core/GameEngine.h"

#include <QWidget>

namespace General {

class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(QWidget* parent = nullptr);

    void setEngine(const GameEngine* engine);
    void setSelectedNation(int nationId);
    void setThemeMode(Theme::Mode mode);
    void setShowArrows(bool show);
    void refresh();

signals:
    void nationClicked(int nationId);
    void nationDoubleClicked(int nationId);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int nationAtPoint(const QPoint& pos) const;
    QRectF computeMapRect() const;

    const GameEngine* m_engine = nullptr;
    int m_selectedNationId = 0;
    int m_hoveredNationId = -1;
    Theme::Mode m_themeMode = Theme::Mode::Dark;
    bool m_showArrows = true;
};

} // namespace General
