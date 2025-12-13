// Copyright (c) 2017-2024 Lukin Aleksandr
// Qt6 port
#include <QApplication>
#include "MainWindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("mJpegPlayer");
    app.setApplicationVersion("1.0");

    MainWindow window;
    window.show();

    return app.exec();
}

