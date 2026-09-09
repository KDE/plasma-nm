/*
    SPDX-FileCopyrightText: 2026 Tushar Gupta <tushar.197712@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "promptwindow.h"

#include "plasma_nm_kdedqml.h"

#include <KLocalizedQmlContext>
#include <KWindowSystem>
#include <KX11Extras>

#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickWindow>

PromptWindow::PromptWindow(QObject *parent)
    : QObject(parent)
{
}

PromptWindow::~PromptWindow()
{
    close();
}

void PromptWindow::show(const QUrl &url, QObject *context)
{
    close();

    if (!m_engine) {
        m_engine = new QQmlEngine(this);

        auto *localizedContext = new KLocalizedQmlContext(m_engine);
        localizedContext->setTranslationDomain(QStringLiteral(TRANSLATION_DOMAIN));
        m_engine->rootContext()->setContextObject(localizedContext);
    }

    auto *promptContext = new QQmlContext(m_engine->rootContext(), this);
    promptContext->setContextProperty(QStringLiteral("prompt"), context);

    QQmlComponent component(m_engine, url);
    if (component.isError()) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "Could not load" << url << component.errorString();
        delete promptContext;
        return;
    }

    QObject *window = component.create(promptContext);
    if (!window) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << "Could not create" << url << component.errorString();
        delete promptContext;
        return;
    }

    window->setParent(promptContext);
    m_window = window;

    auto *quickWindow = qobject_cast<QQuickWindow *>(window);
    if (!quickWindow) {
        qCWarning(PLASMA_NM_KDEDQML_LOG) << url << "is not a Window";
        close();
        return;
    }

    quickWindow->setVisible(true);
    quickWindow->requestActivate();

    if (KWindowSystem::isPlatformX11()) {
        KX11Extras::setState(quickWindow->winId(), NET::KeepAbove);
    }
}

void PromptWindow::close()
{
    if (!m_window) {
        return;
    }

    m_window->setProperty("visible", false);

    m_window->parent()->deleteLater();
    m_window.clear();
}

#include "moc_promptwindow.cpp"
