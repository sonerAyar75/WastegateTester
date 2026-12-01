// PlotWidget.h - hedef / pozisyon icin basit kayan zaman grafigi (QPainter).
// Ek modul (QtCharts) gerektirmez; gomulu cihazda da hafif calisir.
#pragma once

#include <QWidget>
#include <deque>

class PlotWidget : public QWidget {
    Q_OBJECT
public:
    explicit PlotWidget(QWidget* parent = nullptr);

    void addSample(double timeS, double target, double position);
    void clear();
    void setWindowSeconds(double s) { m_windowS = s; update(); }

    QSize sizeHint() const override { return {600, 300}; }

protected:
    void paintEvent(QPaintEvent*) override;

private:
    struct Sample { double t, target, position; };
    std::deque<Sample> m_samples;
    double m_windowS = 10.0;
};
