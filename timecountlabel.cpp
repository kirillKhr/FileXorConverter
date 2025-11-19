#include "timecountlabel.h"

#include <QTime>
#include <QSharedPointer>

TimeCountLabel::TimeCountLabel(QWidget *parent, QPointer<QTimer> trackedTimer):
    QLabel(parent),
    trackedTimer(trackedTimer)
{
    setVisible(false);
    updateTimer.setInterval(DEFAULT_TEXT_UPDATE_INTERVAL_MS);
    connect(&updateTimer, SIGNAL(timeout()), this, SLOT(updateText()));
}

void TimeCountLabel::startTracking(){
    assert((trackedTimer != nullptr)&&"timer should be specified for tracking");

    updateText();
    updateTimer.start();
}


void TimeCountLabel::stopTracking(){
    updateTimer.stop();
}

void TimeCountLabel::activate(){
    setVisible(true);
    startTracking();
}

void TimeCountLabel::deactivate(){
    setVisible(false);
    stopTracking();
}

void TimeCountLabel::updateText(){
    int ms = trackedTimer ? trackedTimer->remainingTime() : 0;
    setText(ms);
}

void TimeCountLabel::setText(int ms){
    QTime time = QTime::fromMSecsSinceStartOfDay(ms);

    QLabel::setText(time.toString("HH:mm:ss"));
}
