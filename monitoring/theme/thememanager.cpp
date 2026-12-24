#include "thememanager.h"

#include <QApplication>
#include <QFile>

ThemeManager::Theme ThemeManager::current_ = ThemeManager::Theme::Dark;

void ThemeManager::apply(Theme theme) {
    current_ = theme;

    const QString path = (theme == Theme::Dark)
        ? QStringLiteral(":/theme/dark.qss")
        : QStringLiteral(":/theme/light.qss");

    QFile f(path);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));
    }
}

ThemeManager::Theme ThemeManager::current() {
    return current_;
}
