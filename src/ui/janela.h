#pragma once
#include "painel.h"
#include "app/estacao.h"

namespace esc {
class Janela:public QWidget {
    Q_OBJECT
    QThread thread;
    Estacao* servico;
    QStackedWidget* paineis;
    QListWidget* lista;
    QLabel* estado;
    QJsonObject motor, dispositivos, ajustes;
    bool carregando=true;
    qint64 ram=0;
    double cpu=0;
    QString gpu;
    QString caminho;
    void inserir(QJsonObject config);
    void menu(QPoint pos);
    void configurar();
    void restaurar();
    void salvar();
    void receber(QJsonObject r);
    Painel* painel(int i) const;
public:
    Janela(QString pasta,QString preferencias);
    ~Janela() override;
signals:
    void comando(QJsonObject acao);
    void disponibilidade(bool pronto);
};
}
