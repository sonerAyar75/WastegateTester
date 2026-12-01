// SPDX-License-Identifier: GPL-3.0-or-later
/**
 * @file    PlotWidget.h
 * @brief   Simple scrolling time plot of target and position (QPainter).
 * @ingroup gui
 *
 * @author    Soner Ayar
 * @copyright Copyright (C) 2024-2026 Soner Ayar. Licensed under the
 *            GNU General Public License v3.0 or later (see LICENSE).
 */
#pragma once

#include <QWidget>
#include <deque>

/**
 * @brief Scrolling plot of the target and the measured position.
 *
 * Drawn with QPainter, so no extra module (QtCharts) is needed and it stays
 * light on embedded targets as well. The Y axis is fixed to 0..100 %; the X
 * axis shows the last setWindowSeconds() seconds.
 *
 * @headerfile PlotWidget.h "PlotWidget.h"
 */
class PlotWidget : public QWidget {
    Q_OBJECT
public:
    /** @brief Create the widget. @param parent Parent widget. */
    explicit PlotWidget(QWidget* parent = nullptr);

    /**
     * @brief Append a sample and drop samples that left the time window.
     * @param timeS     Sample time, s.
     * @param target    Target position, %.
     * @param position  Measured position, %.
     */
    void addSample(double timeS, double target, double position);
    /** @brief Remove all samples. */
    void clear();
    /** @brief Set the visible time span. @param s Seconds. */
    void setWindowSeconds(double s) { m_windowS = s; update(); }

    /** @brief Preferred size. @return 600 x 300. */
    QSize sizeHint() const override { return {600, 300}; }

protected:
    /** @brief Draw the grid, both series and the legend. */
    void paintEvent(QPaintEvent*) override;

private:
    /** @brief One plotted point. */
    struct Sample {
        double t,           ///< Sample time, s.
               target,      ///< Target position, %.
               position;    ///< Measured position, %.
    };
    std::deque<Sample> m_samples;   ///< Samples inside (and just before) the window.
    double m_windowS = 10.0;        ///< Visible time span, s.
};
