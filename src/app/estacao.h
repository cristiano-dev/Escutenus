#pragma once
#include <QObject>
#include <QJsonObject>
#include <memory>

namespace esc {
class Estacao:public QObject {
    Q_OBJECT
    struct Interno;
    std::unique_ptr<Interno> d;
public:
    explicit Estacao(QString modelos,QString motor={});
    ~Estacao() override;
public slots:
    void comando(QJsonObject acao);
signals:
    void evento(QJsonObject dados);
};
}
