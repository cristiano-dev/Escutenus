#include "audio.h"
#include <QtEndian>
#include <bit>
#include <cmath>
#include <cstring>

namespace esc {
namespace {
void exigir(bool ok) {
    if (!ok) throw std::runtime_error("Arquivo WAV inválido, truncado ou com formato incompatível.");
}
quint16 u16(QByteArrayView b,int i) { return qFromLittleEndian<quint16>(b.data()+i); }
quint32 u32(QByteArrayView b,int i) { return qFromLittleEndian<quint32>(b.data()+i); }
}

Bloco extrair(QByteArrayView dados, int canais, int canal, int bits, bool flutuante, bool semSinal) {
    exigir(canais>0 && canais<=256 && canal>=0 && canal<canais);
    exigir((bits==8 && semSinal) || bits==16 || bits==24 || bits==32);
    const int passo = canais*(bits/8);
    exigir(dados.size()%passo==0 && (!flutuante || bits==32));
    Bloco b;
    b.pcm.resize(dados.size()/passo*4);
    for (qsizetype i=canal*(bits/8), j=0; i<dados.size(); i+=passo,j+=4) {
        float x;
        if (bits==8) x = (quint8(dados[i])-128)/128.f;
        else if (bits==16) x = qFromLittleEndian<qint16>(dados.data()+i)/32768.f;
        else if (bits==24) {
            quint32 v = (quint32(u16(dados,i))<<8) | (quint32(quint8(dados[i+2]))<<24);
            x = static_cast<qint32>(v)/2147483648.f;
        } else x = flutuante ? std::bit_cast<float>(u32(dados,i)) :
                              qFromLittleEndian<qint32>(dados.data()+i)/2147483648.f;
        x = std::isfinite(x) ? qBound(-1.f,x,1.f) : 0.f;
        b.pico = qMax(b.pico,std::abs(x));
        std::memcpy(b.pcm.data()+j,&x,4);
    }
    return b;
}

Bloco extrair(QByteArrayView dados, const QAudioFormat& f, int canal) {
    return extrair(dados,f.channelCount(),canal,8*f.bytesPerSample(),
                   f.sampleFormat()==QAudioFormat::Float,f.sampleFormat()==QAudioFormat::UInt8);
}

Wav::Wav(const QString& caminho):arquivo(caminho) {
    exigir(arquivo.open(QIODevice::ReadOnly));
    auto h = arquivo.read(12);
    exigir(h.size()==12 && h.startsWith("RIFF") && h.mid(8)=="WAVE");
    qint64 fim = qint64(u32(h,4))+8, tamanho=0;
    exigir(fim<=arquivo.size());
    while (arquivo.pos()+8<=fim) {
        auto chunk=arquivo.read(8);
        exigir(chunk.size()==8);
        qint64 n=u32(chunk,4), pos=arquivo.pos();
        exigir(pos+n<=fim);
        if (chunk.startsWith("fmt ")) {
            auto f=arquivo.read(qMin<qint64>(n,40));
            exigir(f.size()>=16);
            int tipo=u16(f,0);
            if (tipo==65534 && f.size()>=40) tipo=u16(f,24);
            canais=u16(f,2);
            hz=int(u32(f,4));
            passo=u16(f,12);
            bits=u16(f,14);
            flutuante=tipo==3;
            exigir((tipo==1 || flutuante) && canais>0 && canais<=256 && hz>=8000 && hz<=96000);
            exigir(passo==canais*(bits/8) && (bits==8 || bits==16 || bits==24 || bits==32));
            exigir(!flutuante || bits==32);
        } else if (chunk.startsWith("data") && !base) {
            base=pos;
            tamanho=n;
        }
        exigir(arquivo.seek(pos+n+(n&1)));
    }
    exigir(passo && tamanho>0 && tamanho%passo==0);
    quadros=tamanho/passo;
    buscar(0);
}

void Wav::buscar(qint64 amostra) {
    exigir(amostra>=0 && amostra<=quadros && arquivo.seek(base+amostra*passo));
}

Bloco Wav::ler(int canal, int quantidade) {
    exigir(quantidade>=0 && quantidade<=96000);
    qint64 bytes=qMin<qint64>(quadros-posicao(),quantidade)*passo;
    auto dados=arquivo.read(bytes);
    exigir(dados.size()==bytes);
    return extrair(dados,canais,canal,bits,flutuante,bits==8);
}

QVector<float> Wav::envelope(int canal, int barras) {
    auto origem=posicao();
    QVector<float> picos;
    for (int i=0;i<barras;++i) {
        buscar(quadros*i/barras);
        picos << ler(canal,std::clamp<qint64>(quadros/barras,1,512)).pico;
    }
    buscar(origem);
    return picos;
}
}
