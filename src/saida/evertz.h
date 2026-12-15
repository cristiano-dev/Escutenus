#pragma once
#include <QElapsedTimer>
#include <QTcpSocket>
#include <QHostAddress>
#include <QQueue>
#include <QJsonObject>
#include <QSet>

namespace esc {
class Evertz : public QObject {
    struct Item {QByteArray pares; qint64 instante;};
    QQueue<Item> fila;
    QTcpSocket socket;
    QElapsedTimer tempo;
    QHostAddress ip;
    QString chave, falha;
    QByteArray cabecalho, inicio, resposta;
    int porta=0, idade=0, intervalo=0, negociacao=0;
    qint64 tentar=0, envio=0, prazoConfirmacao=0;
    enum class Fase { Aguardando, Confirmado, Enviando };
    Fase fase=Fase::Aguardando;
    bool telnet=false;
    bool pausado=false, reconectar=true, tentou=false;
    QSet<QString>& reservas;
    void receber();
    void falhar(const QString& motivo);
public:
    explicit Evertz(QSet<QString>& destinos);
    ~Evertz() override;
    bool abrir(const QJsonObject& op, const QByteArray& comandos);
    void adicionar(QByteArray pares,qint64 atraso=0);
    void atualizar();
    void desligar();
    QString estado() const;
    int pendentes() const {return fila.size()+int(socket.bytesToWrite()>0);}
    int descartes=0, conexoes=0;
};
}
