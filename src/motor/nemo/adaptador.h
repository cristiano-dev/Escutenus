#pragma once
#include <QJsonObject>
#include <QJsonArray>
#include <functional>
#include <memory>

namespace esc {
using Processar = std::function<QJsonArray(const QByteArray&, int, bool)>;

class Motor {
    struct Impl;
    std::shared_ptr<Impl> impl;
public:
    Motor(const QString& pasta, const QJsonObject& ajustes);
    QJsonObject identidade() const;
    Processar abrir(const QJsonObject& ajustes, QJsonObject* recebidos=nullptr);
};
}
