#pragma once
#include <QWidget>

class todoProgChart : public QWidget {
public:
    explicit todoProgChart(QWidget* parent = nullptr);
    void setProgress(int done, int total);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    int done = 0;
    int total = 0;
};