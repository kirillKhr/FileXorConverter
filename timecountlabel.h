#ifndef TIMECOUNTLABEL_H
#define TIMECOUNTLABEL_H

#include <QLabel>
#include <QTimer>
#include <QPointer>

class TimeCountLabel : public QLabel
{
    Q_OBJECT
public:

    static const int DEFAULT_TEXT_UPDATE_INTERVAL_MS = 1000;

    explicit TimeCountLabel(QWidget *parent = nullptr, QPointer<QTimer> trackedTimer = nullptr);

public slots:
    inline void setTimerForTracking(QPointer<QTimer> trackedTimer){
        this->trackedTimer = trackedTimer;
        //this->hide()
    }

    void startTracking();
    void stopTracking();

    void activate();
    void deactivate();

private slots:
    void updateText();

private:

    void setText(int ms);

    QPointer<QTimer> trackedTimer;
    QTimer updateTimer;
};

#endif // TIMECOUNTLABEL_H
