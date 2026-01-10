#include <QApplication>
#include "autopatcher.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    AutoPatcher updater;
    updater.setWindowTitle("Game Auto Patcher");
    updater.show();

    return a.exec();
}
