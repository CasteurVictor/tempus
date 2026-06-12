#include "idlemonitor.h"

#include <KIdleTime>

IdleMonitor::IdleMonitor(int thresholdMinutes, QObject *parent)
    : QObject(parent)
{
    connect(KIdleTime::instance(), &KIdleTime::timeoutReached, this, [this](int identifier) {
        if (identifier == m_timeoutId) {
            KIdleTime::instance()->catchNextResumeEvent();
            Q_EMIT idleChanged(true);
        }
    });
    connect(KIdleTime::instance(), &KIdleTime::resumingFromIdle, this, [this] {
        Q_EMIT idleChanged(false);
    });
    setThresholdMinutes(thresholdMinutes);
}

void IdleMonitor::setThresholdMinutes(int minutes)
{
    if (m_timeoutId >= 0) {
        KIdleTime::instance()->removeIdleTimeout(m_timeoutId);
    }
    m_timeoutId = KIdleTime::instance()->addIdleTimeout(minutes * 60 * 1000);
}
