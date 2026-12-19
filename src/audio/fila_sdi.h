#pragma once
#include <QByteArray>
#include <mutex>
#include <optional>

namespace esc {
// O callback do driver entrega PCM intercalado a 48 kHz. A estação
// consome 80 ms por vez e reconecta se perder a continuidade.
class FilaSdi {
    static constexpr int quadrosPorBloco=3840;
    static constexpr int limiteQuadros=24000;
    const int bytesPorQuadro;
    std::mutex mutex;
    QByteArray fila;
    std::optional<qint64> proximaAmostra;
    bool perda=false;
public:
    explicit FilaSdi(int canais):bytesPorQuadro(canais*int(sizeof(qint16))) {}
    void interromper() {
        std::lock_guard lock(mutex);
        perda=true;
    }
    void receber(const void* pcm,long quadros,std::optional<qint64> inicio) {
        std::lock_guard lock(mutex);
        if(perda) return;
        if(!pcm || quadros<=0 || quadros>limiteQuadros ||
           fila.size()>(limiteQuadros-quadros)*bytesPorQuadro ||
           (inicio && proximaAmostra && *inicio!=*proximaAmostra)) {
            perda=true;
            return;
        }
        if(inicio) proximaAmostra=*inicio+quadros;
        else proximaAmostra.reset();
        fila.append(static_cast<const char*>(pcm),quadros*bytesPorQuadro);
    }
    bool consumir(QByteArray& bloco) {
        std::lock_guard lock(mutex);
        bloco.clear();
        if(perda) return false;
        const int bytes=quadrosPorBloco*bytesPorQuadro;
        if(fila.size()>=bytes) {
            bloco=fila.left(bytes);
            fila.remove(0,bytes);
        }
        return true;
    }
};
}
