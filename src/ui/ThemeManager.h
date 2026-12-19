#ifndef THEMEMANAGER_H
#define THEMEMANAGER_H

#include <QString>

class QApplication;
class QWidget;

class ThemeManager {
public:
    enum class Theme { Light };

    static Theme currentTheme() { return Theme::Light; }
    static void applyToApplication(QApplication &app);
    static void applyToWidget(QWidget *widget);
    static QString styleSheet();
};

#endif // THEMEMANAGER_H
