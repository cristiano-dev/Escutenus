#pragma once
#include <QtWidgets>
#include "configuracao/catalogo.h"

namespace esc {
QString tempo(qint64 ms);
QPushButton* botao(const QString& titulo, const QString& nome="plano");
QLabel* rotulo(const QString& texto,const QString& nome={});
QWidget* rolagem(QWidget* corpo);
QIcon icone(const QString& nome);

class Grade:public QWidget {
public:
    QStringList linhas;
    int base=15;
    Grade();
protected:
    void paintEvent(QPaintEvent*) override;
};

class Onda:public QWidget {
public:
    QJsonArray picos;
    qint64 duracao=0,cursor=0,progresso=0;
    int zoom=1;
    std::function<void(qint64)> ir;
    Onda();
    qint64 inicio() const;
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
};

class SeletorDispositivo;
class Editor:public QWidget {
    QFormLayout* form;
    QMap<QString,QWidget*> campos;
    QJsonObject padroes;
    SeletorDispositivo* dispositivo=nullptr;
    bool global;
    void dependencias();
public:
    QComboBox* lista(const QString& chave,QString titulo,QStringList nomes,QVariant padrao);
    QCheckBox* opcao(QString chave,QString titulo,bool padrao);
    QSpinBox* inteiro(QString chave,QString titulo,int de,int ate,int padrao,QString unidade={});
    QLineEdit* linha(QString chave,QString titulo);
    explicit Editor(bool compartilhado=false);
    void parametros();
    void atualizarDispositivos(const QJsonArray& placas,int indice);
    void definir(const QJsonObject& valores);
    QJsonObject valores() const;
    void idiomas(QStringList nomes);
    void restaurar();
};
}
