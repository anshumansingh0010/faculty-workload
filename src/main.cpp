#include <QApplication>
#include <QMessageBox>
#include <QStyleFactory>
#include "db/DatabaseManager.h"
#include "ui/LoginDialog.h"
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("AcademicERP");
    app.setApplicationName("FacultyWorkloadSystem");
    QApplication::setStyle(QStyleFactory::create("Fusion"));

    if (!DatabaseManager::init()) {
        QMessageBox::critical(nullptr, "Startup Error",
                              "Failed to initialize SQLite database.");
        return 1;
    }

    while (true) {
        LoginDialog login;
        if (login.exec() != QDialog::Accepted) {
            break;
        }

        MainWindow window(login.authenticatedUser());
        window.show();
        app.exec();

        if (!window.isLogoutRequested()) {
            break;
        }
    }

    DatabaseManager::close();
    return 0;
}
