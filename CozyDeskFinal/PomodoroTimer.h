#pragma once
#include <QObject>
#include <QTimer>
#include <QString>

class PomodoroTimer : public QObject
{
	Q_OBJECT
public:
	PomodoroTimer(QObject* ptr = nullptr);
	void startTimer(int mins, int secs);
	void pauseTimer();
	void resetTimer();
	bool ispaused() const;
	bool isActive() const;
signals:
	void changeTime(QString time);
	void playSound();
private slots:
	void tickTock();
private:
	QTimer* T;
	int minutes, seconds;
	int paused;
};

