#include "ui/janela.h"

int main(int argc,char** argv) {
    QApplication app(argc,argv);
    app.setApplicationName("Escutenus");
    app.setOrganizationName("Escutenus");
    app.setStyle("Fusion");
    QLocale::setDefault(QLocale(QLocale::Portuguese,QLocale::Brazil));
    auto pasta=QCoreApplication::applicationDirPath()+"/models";
    if(!QDir(pasta).exists()) pasta=QDir(QCoreApplication::applicationDirPath()).absoluteFilePath("../../models");
    auto prefs=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(prefs);
    esc::Janela janela(pasta,prefs+"/estacao.json");
    janela.show();
    return app.exec();
}
