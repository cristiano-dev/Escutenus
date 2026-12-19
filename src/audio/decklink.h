#pragma once
#include <QByteArray>
#include <QJsonArray>
#include <memory>

namespace esc {
class Sdi {
public:
    virtual ~Sdi()=default;
    virtual int canais() const=0;
    virtual bool ler(QByteArray& bloco)=0;
};
QJsonArray listarSdi();
std::shared_ptr<Sdi> abrirSdi(const QString& id,QString& erro);
}
