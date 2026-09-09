/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#ifndef PLASMA_NM_PROMPT_WINDOW_H
#define PLASMA_NM_PROMPT_WINDOW_H

#include <QObject>
#include <QPointer>
#include <QUrl>

class QQmlEngine;

/**
 * Puts a QML window on screen from inside the daemon, which has no window of
 * its own to hang one off. The model driving the window is reached from QML as
 * "prompt", and is what carries the outcome back: this only shows and hides.
 */
class PromptWindow : public QObject
{
    Q_OBJECT

public:
    explicit PromptWindow(QObject *parent = nullptr);
    ~PromptWindow() override;

    /**
     * Creates @p url and shows it with @p context bound to "prompt". Ownership
     * of @p context stays with the caller. Any window already up is closed.
     */
    void show(const QUrl &url, QObject *context);
    void close();

private:
    QQmlEngine *m_engine = nullptr;
    QPointer<QObject> m_window;
};

#endif // PLASMA_NM_PROMPT_WINDOW_H
