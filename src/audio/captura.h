#pragma once
#include <QAudioSource>
#include <QAudioDevice>
#include <QJsonArray>
#include <QElapsedTimer>
#include <memory>
#include "audio.h"

namespace esc {
QJsonArray dispositivos();
class Captura {
    std::unique_ptr<QAudioSource> fonte;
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
