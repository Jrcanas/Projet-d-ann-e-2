#include <QApplication>
#include "controllers/AppController.hpp"

#ifdef __linux__
    #include <X11/Xlib.h>
#endif

int main(int argc, char *argv[]) {
    #ifdef __linux__
        // Indispensable pour éviter l'erreur BadWindow/X11 sur Linux
        qputenv("QT_QPA_PLATFORM", "xcb"); // Forcer Qt à utiliser X11
        XInitThreads(); // Cette fonction permet d'utiliser X11 de manière multi-threadée
    #endif
    QApplication app(argc, argv);

    AppController controller;
    controller.start();

    return app.exec();
}
