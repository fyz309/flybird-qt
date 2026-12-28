#include <QApplication>
#include <QSettings>
#include <QStandardPaths>
#include "game.h"

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);

    a.setApplicationName("FlyBird");
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    QSettings records(dir + "/highscores.ini", QSettings::IniFormat);
    Game game(nullptr, &records);
    game.show();

    return a.exec();
}
