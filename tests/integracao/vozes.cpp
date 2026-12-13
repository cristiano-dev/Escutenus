#include "sessoes/sessao.h"
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QDebug>

using namespace esc;
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    auto pasta=app.arguments().value(1);
    for(const QString nome:{"A","B"}) {
        QFile log(pasta+"/a/"+nome+"-3.jsonl");
        QFile referencia(pasta+"/fontes/"+nome+".json");
        if(!log.open(QFile::ReadOnly) || !referencia.open(QFile::ReadOnly)) return 1;
        auto turnos=QJsonDocument::fromJson(referencia.readAll()).array();
        Publicacao controle;
        QStringList original,publicado;
        QSet<int> detectados;
        int indevidos=0, zeros=0;
        while(!log.atEnd()) {
            auto e=QJsonDocument::fromJson(log.readLine()).object();
            if(e["final"].toBool()) for(auto w:e["palavras"].toArray())
                original<<w.toArray().at(0).toString();
            for(auto w:controle.aplicar(e)) {
                publicado<<w.texto;
                zeros+=w.voz==0;
                if(!w.troca) continue;
                int alinhado=-1;
                for(int i=1;i<turnos.size();++i) {
                    auto inicio=turnos.at(i).toArray().at(1).toInteger();
                    if(!detectados.contains(i) && std::abs(inicio-w.inicio)<=1000) alinhado=i;
                }
                if(alinhado>=0) detectados.insert(alinhado);
                else ++indevidos;
            }
        }
        auto omitidos=turnos.size()-1-detectados.size();
        qInfo()<<nome<<"palavras"<<publicado.size()<<"sem voz"<<zeros<<"acertos"<<detectados.size()
               <<"indevidos"<<indevidos<<"omissões"<<omitidos<<"igual ao final"<<(original==publicado);
        if(publicado.isEmpty() || original!=publicado || indevidos || omitidos) return 2;
    }
}
