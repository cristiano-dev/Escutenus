#pragma once
#include <QAudioFormat>
#include <QFile>
#include <QVector>
#include <span>

namespace esc {
struct Bloco {
    QByteArray pcm;
    float pico = 0;
};
Bloco extrair(QByteArrayView dados, int canais, int canal, int bits, bool flutuante, bool semSinal=false);
Bloco extrair(QByteArrayView dados, const QAudioFormat& formato, int canal);

class Wav {
    QFile arquivo;
    qint64 base = 0, quadros = 0;
    int bits = 0, passo = 0;
    bool flutuante = false;
public:
    int canais = 0, hz = 0;
    explicit Wav(const QString& caminho);
    qint64 total() const { return quadros; }
    qint64 posicao() const { return (arquivo.pos()-base)/passo; }
    qint64 ms() const { return posicao()*1000/hz; }
    qint64 duracao() const { return total()*1000/hz; }
    void buscar(qint64 amostra);
    Bloco ler(int canal, int quantidade);
    QVector<float> envelope(int canal, int barras=1800);
};
}
