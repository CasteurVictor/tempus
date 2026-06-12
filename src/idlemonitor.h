#pragma once

#include <QObject>

// Thin wrapper around KIdleTime: emits idleChanged(true) after the threshold
// of inactivity and idleChanged(false) on the next user activity.
class IdleMonitor : public QObject
{
    Q_OBJECT
public:
    explicit IdleMonitor(int thresholdMinutes, QObject *parent = nullptr);

    void setThresholdMinutes(int minutes);

Q_SIGNALS:
    void idleChanged(bool idle);

private:
    int m_timeoutId = -1;
};
