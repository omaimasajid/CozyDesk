#include "PomodoroTimer.h"

PomodoroTimer::PomodoroTimer(QObject* p) : QObject(p) {

	T = new QTimer(this);
	minutes = 0;
	seconds = 0;

	connect(T, &QTimer::timeout, this, &PomodoroTimer::tickTock);
}

void PomodoroTimer::tickTock() {
	seconds--;
	if (seconds < 0) {
		seconds = 59;
		minutes--;
	}
	if (minutes < 0) {
		T->stop();
		emit playSound();
		emit changeTime("00:00");
		return;
	}

	// formatting time
	QString time = QString("%1:%2").arg(minutes, 2, 10, QChar('0')).arg(seconds, 2, 10, QChar('0'));
	emit changeTime(time);
}

bool PomodoroTimer::ispaused() const {
	return paused;
}

bool PomodoroTimer::isActive() const {
	return T->isActive();
}
void PomodoroTimer::startTimer(int m, int s) {
	if (T->isActive())
		return;
	if (!paused) {
		minutes = m;
		seconds = s;
	}
	paused = false;
	T->start(1000);
}

void PomodoroTimer::pauseTimer() {
	if (!T->isActive())
		return;
	T->stop();
	paused = true;
}

void PomodoroTimer::resetTimer() {
	T->stop();
	minutes = 0;
	seconds = 0;
	emit changeTime("00:00");
	paused = false;
}

