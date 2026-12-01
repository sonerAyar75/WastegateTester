// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    PlotWidget.cpp
 * @brief   Implementation of PlotWidget.
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */

#include "PlotWidget.h"

#include <QPainter>
#include <QPainterPath>

PlotWidget::PlotWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(300, 180);
    setAutoFillBackground(true);
}

void PlotWidget::addSample(double timeS, double target, double position) {
    m_samples.push_back({timeS, target, position});
    while (!m_samples.empty() && m_samples.front().t < timeS - m_windowS - 1.0)
        m_samples.pop_front();
    update();
}

void PlotWidget::clear() {
    m_samples.clear();
    update();
}

void PlotWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const QRectF area = QRectF(rect()).adjusted(44, 10, -12, -26);
    p.fillRect(rect(), palette().base());

    // Grid + axes (Y: 0..100 %)
    QPen gridPen(palette().mid().color(), 1, Qt::DotLine);
    p.setFont(QFont(font().family(), 8));
    for (int v = 0; v <= 100; v += 20) {
        const double y = area.bottom() - v / 100.0 * area.height();
        p.setPen(gridPen);
        p.drawLine(QPointF(area.left(), y), QPointF(area.right(), y));
        p.setPen(palette().text().color());
        p.drawText(QRectF(0, y - 8, area.left() - 6, 16), Qt::AlignRight | Qt::AlignVCenter,
                   QString::number(v) + " %");
    }

    const double tEnd = m_samples.empty() ? m_windowS : m_samples.back().t;
    const double tStart = tEnd - m_windowS;

    for (int s = 0; s <= int(m_windowS); s += 2) {
        const double x = area.left() + s / m_windowS * area.width();
        p.setPen(gridPen);
        p.drawLine(QPointF(x, area.top()), QPointF(x, area.bottom()));
        p.setPen(palette().text().color());
        p.drawText(QRectF(x - 20, area.bottom() + 4, 40, 16), Qt::AlignCenter,
                   QString::number(-(m_windowS - s), 'f', 0) + " s");
    }

    p.setPen(palette().text().color());
    p.drawRect(area);

    auto toPoint = [&](double t, double v) {
        return QPointF(area.left() + (t - tStart) / m_windowS * area.width(),
                       area.bottom() - qBound(0.0, v, 100.0) / 100.0 * area.height());
    };

    auto drawSeries = [&](bool target, const QColor& color) {
        QPainterPath path;
        bool first = true;
        for (const auto& s : m_samples) {
            if (s.t < tStart) continue;
            const QPointF pt = toPoint(s.t, target ? s.target : s.position);
            if (first) { path.moveTo(pt); first = false; }
            else path.lineTo(pt);
        }
        p.setPen(QPen(color, target ? 1.5 : 2.0, target ? Qt::DashLine : Qt::SolidLine));
        p.drawPath(path);
    };

    p.save();
    p.setClipRect(area);
    const QColor targetColor(220, 120, 0);
    const QColor positionColor(30, 110, 220);
    drawSeries(true, targetColor);
    drawSeries(false, positionColor);
    p.restore();

    // Legend
    const QPointF lg(area.left() + 8, area.top() + 8);
    p.setPen(QPen(targetColor, 2, Qt::DashLine));
    p.drawLine(lg + QPointF(0, 6), lg + QPointF(18, 6));
    p.setPen(palette().text().color());
    p.drawText(lg + QPointF(22, 10), tr("Target"));
    p.setPen(QPen(positionColor, 2));
    p.drawLine(lg + QPointF(80, 6), lg + QPointF(98, 6));
    p.setPen(palette().text().color());
    p.drawText(lg + QPointF(102, 10), tr("Position"));
}
