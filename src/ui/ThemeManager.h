#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QString>

class QWidget;

class ThemeManager {
public:
    enum class Theme { Light, Dark };

    static Theme currentTheme();
    static void setTheme(Theme theme);
    static void applyToWidget(QWidget *widget);
    static QString styleSheet(Theme theme);
};

#endif // THEMEMANAGER_H
