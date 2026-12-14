#pragma once
#include <QAudioFormat>
#include <QJsonArray>
#include <QJsonObject>
#include <memory>

namespace esc {
class EntradaPulse {
public:
    virtual ~EntradaPulse()=default;
    virtual bool ler(QByteArray& bloco)=0;
};
bool listarPulse(QJsonArray& lista);
std::shared_ptr<EntradaPulse> abrirPulse(const QJsonObject& dispositivo,QAudioFormat& formato);
}
