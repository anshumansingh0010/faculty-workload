#include <QApplication>
#include <QMessageBox>
#include <QStyleFactory>
#include "db/DatabaseManager.h"
#include "ui/MainWindow.h"
#include "ui/ThemeManager.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("AcademicERP");
    app.setApplicationName("FacultyWorkloadSystem");
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    ThemeManager::applyToApplication(app);

    if (!DatabaseManager::init()) {
        QMessageBox::critical(nullptr, "Startup Error",
                              "Failed to initialize SQLite database.");
        return 1;
    }

    MainWindow window;
    window.show();
    const int exitCode = app.exec();

    DatabaseManager::close();
    return exitCode;
}
