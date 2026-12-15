#include "cea.h"
#include <bit>

namespace esc {
namespace {
char impar(int v) {return char(v | ((std::popcount(unsigned(v))%2==0) ? 128 : 0));}
const auto especiais=QStringLiteral("®°½¿™¢£♪à èâêîôû");
const auto extensao1=QStringLiteral("ÁÉÓÚÜü‘¡*’—©℠•“”ÀÂÇÈÊËëÎÏïÔÙùÛ«»");
const auto extensao2=QStringLiteral("ÃãÍÌìÒòÕõ{}\\^_|~ÄäÖöß¥¤│ÅåØø┌┐└┘");
const auto substitutos=QStringLiteral("áéíóúç÷Ññ■");
constexpr int codigos[]={42,92,94,95,96,123,124,125,126,127};
bool estendido(QChar c) {return extensao1.contains(c) || extensao2.contains(c);}
}

Cea::Cea(QJsonObject op) :
    largura(qBound(8,op["largura"].toInt(32),32)),
    linhas(qBound(2,op["linhas"].toInt(2),4)),
    base(qBound(linhas,op["base"].toInt(15),15)),
    canal(op["cc"].toInt(1)%2 ? 0:8), maiusculas(op["maiusculas"].toBool(true)) {}

QByteArray Cea::par(int a,int b) const {
    return QByteArray(1,impar(a|canal))+impar(b);
}

QByteArray Cea::pac() const {
    static constexpr int enderecos[]={0x1140,0x1160,0x1240,0x1260,0x1540,0x1560,0x1640,0x1660,
                                     0x1740,0x1760,0x1040,0x1340,0x1360,0x1440,0x1460};
    int valor=enderecos[base-1];
    return par(valor>>8,valor&255);
}

QByteArray Cea::iniciar() const {
    return par(0x14,0x2c)+par(0x14,0x23+linhas)+pac();
}

QByteArray Cea::texto(QString& s) const {
    QByteArray dados;
    auto alinhar=[&] {if (dados.size()%2) dados+=impar(0);};
    for (auto& c:s) {
        int pos=especiais.indexOf(c);
        if(pos>=0) {
            alinhar();
            dados+=par(0x11,0x30+pos);
        } else if (estendido(c)) {
            bool primeira=extensao1.contains(c);
            dados+=impar(' ');
            alinhar();
            dados+=par(primeira?0x12:0x13,0x20+(primeira?extensao1:extensao2).indexOf(c));
        } else if ((pos=substitutos.indexOf(c))>=0) dados+=impar(codigos[pos]);
        else {
            if(c.unicode()<32 || c.unicode()>122 || c=='`') c='?';
            dados+=impar(c.unicode());
        }
    }
    alinhar();
    return dados;
}

QByteArray Cea::publicar(const Palavra& p,bool colar) {
    QByteArray dados;
    auto rolar=[&] {
        dados+=par(0x14,0x2d)+pac();
        grade.append(QString());
        if (grade.size()>linhas) grade.removeFirst();
    };
    auto s=p.texto.normalized(QString::NormalizationForm_C).simplified();
    if (s.isEmpty()) return {};
    if(maiusculas) s=s.toUpper();
    s.replace(u'’',u'\'').replace(u'█',u'■');
    if(p.troca) {
        if(!grade.last().isEmpty()) rolar();
        s.prepend(">> ");
    }
    if(!grade.last().isEmpty()) {
        // Na coluna 32 o cursor satura. O recuo implícito do código estendido
        // apagaria a coluna 31 em vez do espaço de substituição.
        const auto fim=grade.last().size()+s.size()+int(!colar);
        if(fim>largura || (fim==32 && estendido(s.back()))) rolar();
        else if(!colar) s.prepend(' ');
    }
    while(!s.isEmpty()) {
        auto trecho=s.left(largura-grade.last().size());
        if(trecho.size()==32 && estendido(trecho.back())) trecho.chop(1);
        s.remove(0,trecho.size());
        dados+=texto(trecho);
        grade.last()+=trecho;
        if(!s.isEmpty()) rolar();
    }
    return dados;
}
}
