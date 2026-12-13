#include "captura.h"
#include <QMediaDevices>
#include <QJsonObject>

namespace esc {
QJsonArray dispositivos() {
    QJsonArray lista;
    if(qEnvironmentVariableIsSet("ESC_SEM_AUDIO_FISICO")) return lista;
#ifdef ESC_DECKLINK
    lista=listarSdi();
#endif
    for (const auto& d:QMediaDevices::audioInputs())
        lista.append(QJsonObject{{"nome",d.description()},{"id",QString::fromLatin1(d.id().toBase64())},
                                 {"canais",d.preferredFormat().channelCount()}});
    return lista;
}

Captura::Captura(const QString& id) {
    if(qEnvironmentVariableIsSet("ESC_SEM_AUDIO_FISICO")) return;
#ifdef ESC_DECKLINK
    if(id.startsWith("sdi:")) {
        sdi=abrirSdi(id);
        if(!sdi) return;
        formato.setSampleRate(48000);
        formato.setChannelCount(sdi->canais());
        formato.setSampleFormat(QAudioFormat::Int16);
        return;
    }
#endif
    for(const auto& d:QMediaDevices::audioInputs()) {
        if(d.id().toBase64()!=id.toLatin1()) continue;
        formato=d.preferredFormat();
        if(formato.sampleRate()<8000 || formato.sampleRate()>96000) break;
        fonte=std::make_unique<QAudioSource>(d,formato);
        fonte->setBufferSize(formato.bytesForDuration(500000));
        entrada=fonte->start();
        ultima.start();
        break;
    }
}

bool Captura::consultar() {
    dados.clear();
    if(sdi) return sdi->ler(dados);
    if(!entrada || fonte->state()==QAudio::StoppedState || ultima.elapsed()>2000) return false;
    int bytes=formato.bytesForDuration(80000);
    pendente+=entrada->read(bytes-pendente.size());
    if(pendente.size()==bytes) {
        dados.swap(pendente);
        ultima.restart();
    }
    return true;
}
}
