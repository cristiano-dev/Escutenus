#include "legendas/cea.h"
#include "saida/evertz.h"
#include <QCoreApplication>
#include <QJsonDocument>
#include <QTimer>
#include <cstdio>

using namespace esc;

// As hipóteses são sintéticas. A confirmação, a composição e o cliente são os da estação.
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    const int cc=app.arguments().value(2).toInt();
    if(cc<1 || cc>4) return 1;
    QJsonObject op{{"host","127.0.0.1"},{"porta",app.arguments().value(1).toInt()},
        {"enviar",true},{"reconectar",false},{"ritmo",29},{"idade",15000},{"cc",cc},
        {"linhas",cc==2?2:cc==3?4:3},{"base",cc==3?4:16-cc},
        {"largura",cc==1?14:cc==4?8:32},{"maiusculas",cc%2==1}};
    QSet<QString> destinos;
    Evertz saida(destinos);
    Cea cea(op);
    Publicacao publicacao;
    if(!saida.abrir(op,cea.iniciar())) return 2;
    QJsonArray previas;
    auto publicar=[&](const Palavra& palavra,bool colar=false) {
        const auto pares=cea.publicar(palavra,colar);
        saida.adicionar(pares);
        previas.append(QJsonObject{{"hex",QString::fromLatin1(pares.toHex())},
                                   {"grade",QJsonArray::fromStringList(cea.tela())}});
    };
    auto aplicar=[&](QStringList palavras,bool final=true,int voz=1) {
        QJsonArray tokens;
        for(const auto& palavra:palavras) tokens.append(QJsonArray{palavra,0,0,voz});
        for(const auto& p:publicacao.aplicar({{"palavras",tokens},{"final",final}})) publicar(p);
    };
    switch(cc) {
    case 1:
        aplicar({"LINHA","ANTERIOR"});
        aplicar({"O","BRASIO"},false);
        aplicar({"O","BRASIL"},false);
        aplicar({"O","BRASIL"});
        break;
    case 2:
        aplicar({"d’água","█","■","açaí","câmara","avô","à","saúde"});
        break;
    case 3:
        aplicar({QString(31,'A')+"Ã",QString(30,'B'),"É",QString(32,'C')});
        break;
    case 4:
        aplicar({"pão","céu","órgãos","você"});
        aplicar({"ação","útil","hoje"},true,2);
        publicar({"."},true);
        break;
    }
    QTimer ciclo;
    QObject::connect(&ciclo,&QTimer::timeout,[&] {
        saida.atualizar();
        if(!saida.pendentes()) app.exit(saida.descartes?3:0);
    });
    ciclo.start(5);
    QTimer::singleShot(12000,&app,[&] {app.exit(4);});
    const int resultado=app.exec();
    saida.desligar();
    QJsonObject dados{{"inicio",QString::fromLatin1(cea.iniciar().toHex())},{"previas",previas}};
    std::puts(QJsonDocument(dados).toJson(QJsonDocument::Compact).constData());
    return resultado;
}
