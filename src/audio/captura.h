#pragma once
#include <QAudioSource>
#include <QAudioDevice>
#include <QJsonArray>
#include <QJsonObject>
#include <QElapsedTimer>
#include <memory>
#include "audio.h"
#include "decklink.h"

namespace esc {
class EntradaPulse;
QJsonArray dispositivos();
class Captura {
    std::unique_ptr<QAudioSource> fonte;
    std::shared_ptr<Sdi> sdi;
    std::shared_ptr<EntradaPulse> pulse;
    QIODevice* entrada=nullptr;
    QElapsedTimer ultima;
    QByteArray pendente;
public:
    QAudioFormat formato;
    QString erro;
    QByteArray dados;
    explicit Captura(const QJsonObject& dispositivo);
    bool consultar();
};
}
