#pragma once
#include <QAudioSource>
#include <QAudioDevice>
#include <QJsonArray>
#include <QElapsedTimer>
#include <memory>
#include "audio.h"
#include "decklink.h"

namespace esc {
QJsonArray dispositivos();
class Captura {
    std::unique_ptr<QAudioSource> fonte;
    std::shared_ptr<Sdi> sdi;
    QIODevice* entrada=nullptr;
    QElapsedTimer ultima;
    QByteArray pendente;
public:
    QAudioFormat formato;
    QByteArray dados;
    explicit Captura(const QString& id);
    bool consultar();
};
}
