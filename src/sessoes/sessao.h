#pragma once
#include <QJsonArray>
#include <QJsonObject>
#include <QQueue>
#include <QSet>
#include <QUuid>

namespace esc {
inline QString identidade() {return QUuid::createUuid().toString(QUuid::WithoutBraces);}
inline QJsonObject nova(QString nome, QJsonObject copia={}) {
    copia["id"]=identidade();
    copia["nome"]=nome.trimmed();
    copia.remove("host");
    copia.remove("enviar");
    return copia;
}

struct Geracao {
    QString id;
    qint64 g=0, enviada=0, recebida=0;
    bool ativa=false;
    void iniciar() {++g; ativa=true; enviada=recebida=0;}
    void parar() {ativa=false;}
    bool aceitar(const QJsonObject& evento) {
        if (!ativa || evento["v"]!=1 || evento["id"]!=id || evento["g"].toInteger()!=g ||
            evento["s"].toInteger()!=recebida+1 || recebida>=enviada) return false;
        ++recebida;
        return true;
    }
    qint64 fila() const { return enviada-recebida; }
};

struct Palavra {
    QString texto;
    qint64 inicio=0, fim=0;
    int voz=0;
    bool troca=false;
};

class Publicacao {
    QJsonArray anterior;
    int publicadas=0, ultimaVoz=0;
public:
    QList<Palavra> aplicar(const QJsonObject& evento, qint64 origem=0) {
        const auto atual=evento["palavras"].toArray();
        const bool final=evento["final"].toBool();
        QList<Palavra> saida;
        // O último token pode ser apenas o começo de uma palavra.
        for(int i=publicadas;i<atual.size();++i) {
            auto w=atual[i].toArray();
            if(!final && (i+1==atual.size() || i>=anterior.size() ||
                          anterior[i].toArray().at(0)!=w.at(0))) break;
            int voz=w.at(3).toInt();
            bool troca=voz>0 && ultimaVoz>0 && voz!=ultimaVoz;
            saida.append({w.at(0).toString(),origem+w.at(1).toInteger(),origem+w.at(2).toInteger(),voz,troca});
            if(voz>0) ultimaVoz=voz;
            ++publicadas;
        }
        anterior=final ? QJsonArray() : atual;
        if(final) publicadas=0;
        return saida;
    }
};
}
