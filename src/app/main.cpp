#include "ui/janela.h"
#include "audio/captura.h"
#include <iostream>

int main(int argc,char** argv) {
    if(argc==2 && QByteArray(argv[1])=="--listar-entradas") {
        QCoreApplication consulta(argc,argv);
        auto lista=QJsonDocument(esc::dispositivos()).toJson(QJsonDocument::Compact);
        std::cout<<lista.constData()<<std::endl;
        return 0;
    }
    QApplication app(argc,argv);
    app.setApplicationName("Escutenus");
    app.setOrganizationName("Escutenus");
    app.setStyle("Fusion");
    QLocale::setDefault(QLocale(QLocale::Portuguese,QLocale::Brazil));
    auto pasta=QCoreApplication::applicationDirPath()+"/models";
    if(!QDir(pasta).exists()) pasta=QDir(QCoreApplication::applicationDirPath()).absoluteFilePath("../../models");
    auto prefs=QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(prefs);
    bool verificar=app.arguments().contains("--verificar");
    esc::Janela janela(pasta,verificar?QString():prefs+"/estacao.json");
    if(verificar) {
        QObject::connect(&janela,&esc::Janela::disponibilidade,&app,[&app](bool pronto){
            std::cout<<(pronto?"Motor pronto em prévia":"Falha na inicialização")<<std::endl;
            QTimer::singleShot(100,&app,[pronto]{QCoreApplication::exit(pronto?0:2);});
        });
        QTimer::singleShot(60000,&app,[]{QCoreApplication::exit(3);});
    }
    janela.show();
    return app.exec();
}
