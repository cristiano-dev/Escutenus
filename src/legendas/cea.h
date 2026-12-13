#pragma once
#include "sessoes/sessao.h"

namespace esc {
class Cea {
    int largura, linhas, base, canal;
    bool maiusculas;
    QStringList grade{QString()};
    QByteArray par(int a,int b) const;
    QByteArray pac() const;
    QByteArray texto(QString& s) const;
public:
    explicit Cea(QJsonObject op={});
    QByteArray iniciar() const;
    QByteArray publicar(const Palavra& p, bool colar=false);
    QStringList tela() const {return grade;}
    int linhaBase() const {return base;}
};
}
