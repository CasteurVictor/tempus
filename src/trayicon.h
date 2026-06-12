#pragma once

#include <QObject>

class Engine;
class KStatusNotifierItem;
class QAction;
class QWindow;

class TrayIcon : public QObject
{
    Q_OBJECT
public:
    explicit TrayIcon(Engine *engine, QObject *parent = nullptr);

    void setWindow(QWindow *window);

private:
    void refresh();

    Engine *m_engine;
    KStatusNotifierItem *m_sni;
    QAction *m_pauseAction;
};
