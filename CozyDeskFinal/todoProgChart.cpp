#include "todoProgChart.h"
#include <QPainter>

todoProgChart::todoProgChart(QWidget* parent) : QWidget(parent) {
    setMinimumSize(90, 90);
}

void todoProgChart::setProgress(int d, int t) {
    done = d;
    total = t;
    update();
}

void todoProgChart::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    int side = qMin(width(), height());
    qreal pen = side * 0.14;
    QRectF r((width() - side) / 2.0 + pen / 2, (height() - side) / 2.0 + pen / 2, side - pen, side - pen);

    p.setPen(QPen(QColor("#B4BFDE"), pen));
    p.drawEllipse(r);

    double frac = total ? double(done) / total : 0.0;
    if (frac > 0) {
        QPen fg(QColor("#5A678F"), pen);
        fg.setCapStyle(Qt::RoundCap);
        p.setPen(fg);
        p.drawArc(r, 90 * 16, -int(frac * 360 * 16));
    }

    p.setPen(QColor("#1a1a3c"));
    QFont f = font();
    f.setBold(true);
    f.setPixelSize(int(side * 0.2));
    p.setFont(f);
    p.drawText(rect(), Qt::AlignCenter,
    QString::number(int(frac * 100 + 0.5)) + "%");
}