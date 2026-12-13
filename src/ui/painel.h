#pragma once
#include "componentes.h"
#include "sessoes/sessao.h"

namespace esc {
class Painel:public QWidget {
    Q_OBJECT
    QLabel *titulo,*modo,*voz,*latencia,*aviso,*fonte,*arquivo,*conexao,*modelos;
    QPushButton *acao,*parar,*reiniciar;
    QTabWidget* abas;
    QComboBox* velocidade;
    QListWidget* historico;
    QTreeWidget* arvore;
    QCheckBox* canais;
    QProgressBar* nivel;
    QWidget* linha;
    Onda* onda;
    Grade* grade;
    Editor *ia,*legenda,*saida;
    QJsonArray dispositivos,idiomas;
    QJsonObject origem,metricas;
    QString erro;
    qint64 geracao=0;
    int nCanais=1;
    bool ligado=false,pausado=false,aberto=false,pronto=false,semSom=false;
    bool novoTrecho=true,consultando=false;
    void operacao();
    void entrada();
    void ajustes();
    void atualizar();
    void fontes();
    void selecionar(QString id,QString nome,int canal,QString caminho={});
    void navegar(qint64 ms);
    void iniciar(qint64 pos);
    void terminar();
    void palavra(QJsonObject e);
public:
    explicit Painel(QJsonObject op);
    QString nome() const {return titulo->text();}
    QString id() const {return origem["id"].toString();}
    bool ativo() const {return ligado;}
    void renomear(QString nome);
    QJsonObject preferencias() const;
    QString diagnostico() const;
    void receber(QJsonObject e);
    void consultar();
signals:
    void comando(QJsonObject dados);
    void publicado(QJsonObject dados);
    void estado(QString nome,QString situacao,QString cor);
};
}
