#include "pulse.h"
#include <QElapsedTimer>
#include <QThread>
#include <pulse/pulseaudio.h>

namespace esc {
namespace {
// Cada conexão pertence a uma só thread. A consulta de fontes roda apenas no
// processo auxiliar. Durante a operação a estação só itera sem bloqueio.
class Conexao {
    pa_mainloop* loop=pa_mainloop_new();
public:
    pa_context* contexto=loop?pa_context_new(pa_mainloop_get_api(loop),"Escutenus"):nullptr;
    Conexao()=default;
    Conexao(const Conexao&)=delete;
    Conexao& operator=(const Conexao&)=delete;
    ~Conexao() {
        if(contexto) {
            pa_context_disconnect(contexto);
            pa_context_unref(contexto);
        }
        if(loop) pa_mainloop_free(loop);
    }
    bool conectar() {
        return contexto && pa_context_connect(contexto,nullptr,PA_CONTEXT_NOAUTOSPAWN,nullptr)>=0;
    }
    bool atualizar() {
        for(int i=0;i<16;++i) {
            int n=pa_mainloop_iterate(loop,0,nullptr);
            if(n<0) return false;
            if(!n) break;
        }
        return PA_CONTEXT_IS_GOOD(pa_context_get_state(contexto));
    }
};

struct Lista {
    QJsonArray itens;
    int fim=0;
    static void adicionar(pa_context*,const pa_source_info* info,int fim,void* dados) {
        auto& lista=*static_cast<Lista*>(dados);
        if(fim) {lista.fim=fim;return;}
        if(!info || !info->name || !info->sample_spec.channels) return;
        const QByteArray nome(info->name);
        const bool monitor=info->monitor_of_sink!=PA_INVALID_INDEX || info->monitor_of_sink_name;
        QString titulo=QString::fromUtf8(pa_proplist_gets(info->proplist,"node.nick")).trimmed();
        if(titulo.isEmpty()) titulo=QString::fromUtf8(info->description).trimmed();
        if(titulo.isEmpty()) titulo=QString::fromUtf8(nome);
        if(monitor) titulo.prepend("Monitor da saída — ");
        // O mesmo identificador Base64 do Qt permite restaurar entradas já salvas.
        lista.itens.append(QJsonObject{{"id",QString::fromLatin1(nome.toBase64())},
            {"nome",titulo+" · PipeWire/PulseAudio"},{"backend","pulse"},{"monitor",monitor},
            {"canais",info->sample_spec.channels},{"hz",int(info->sample_spec.rate)}});
    }
};

class Fluxo final:public EntradaPulse {
    Conexao conexao;
    pa_stream* stream=nullptr;
    const QByteArray nome;
    const QAudioFormat formato;
    QByteArray fila;
    QElapsedTimer ultima;
    bool solicitou=false, falhou=false;

    static void iniciar(pa_context* contexto,const pa_source_info* info,int fim,void* dados) {
        auto& f=*static_cast<Fluxo*>(dados);
        if(fim>0) return;
        if(fim<0 || !info || f.nome!=info->name || info->channel_map.channels!=f.formato.channelCount()) {
            f.falhou=true;
            return;
        }
        pa_sample_spec spec{PA_SAMPLE_FLOAT32LE,uint32_t(f.formato.sampleRate()),info->channel_map.channels};
        f.stream=pa_stream_new(contexto,"Entrada de áudio",&spec,&info->channel_map);
        if(!f.stream) {f.falhou=true;return;}
        pa_stream_set_overflow_callback(f.stream,[](pa_stream*,void* p){
            static_cast<Fluxo*>(p)->falhou=true;
        },&f);
        pa_buffer_attr buffer{uint32_t(f.formato.bytesForDuration(500000)),UINT32_MAX,
            UINT32_MAX,UINT32_MAX,uint32_t(f.formato.bytesForDuration(20000))};
        auto flags=pa_stream_flags_t(PA_STREAM_DONT_MOVE|PA_STREAM_NO_REMIX_CHANNELS|PA_STREAM_ADJUST_LATENCY);
        if(pa_stream_connect_record(f.stream,info->name,&buffer,flags)<0) f.falhou=true;
    }
public:
    Fluxo(QByteArray nome,QAudioFormat formato):nome(std::move(nome)),formato(formato) {
        ultima.start();
        falhou=!conexao.conectar();
    }
    ~Fluxo() override {
        if(stream) {
            pa_stream_disconnect(stream);
            pa_stream_unref(stream);
        }
    }
    bool ler(QByteArray& bloco) override {
        if(falhou || ultima.elapsed()>2000 || !conexao.atualizar() || falhou) return false;
        if(!solicitou && pa_context_get_state(conexao.contexto)==PA_CONTEXT_READY) {
            auto op=pa_context_get_source_info_by_name(conexao.contexto,nome.constData(),iniciar,this);
            if(!op) return false;
            pa_operation_unref(op);
            solicitou=true;
        }
        if(!stream) return true;
        const auto estado=pa_stream_get_state(stream);
        if(estado!=PA_STREAM_READY) return PA_STREAM_IS_GOOD(estado);
        if(nome!=pa_stream_get_device_name(stream)) return false;
        const auto tamanho=formato.bytesForDuration(80000);
        while(fila.size()<tamanho && pa_stream_readable_size(stream)>0) {
            const void* pcm=nullptr;
            size_t bytes=0;
            if(pa_stream_peek(stream,&pcm,&bytes)<0) return false;
            if(!bytes) break;
            if(!pcm || bytes>size_t(formato.bytesForDuration(500000))) return false;
            fila.append(static_cast<const char*>(pcm),qsizetype(bytes));
            if(pa_stream_drop(stream)<0) return false;
        }
        if(fila.size()>=tamanho) {
            bloco=fila.left(tamanho);
            fila.remove(0,tamanho);
            ultima.restart();
        }
        return true;
    }
};
}

bool listarPulse(QJsonArray& lista) {
    Lista resultado;
    Conexao conexao;
    if(!conexao.conectar()) return false;
    QElapsedTimer tempo;
    tempo.start();
    bool solicitou=false;
    while(!resultado.fim && tempo.elapsed()<1500) {
        if(!conexao.atualizar()) return false;
        if(!solicitou && pa_context_get_state(conexao.contexto)==PA_CONTEXT_READY) {
            auto op=pa_context_get_source_info_list(conexao.contexto,Lista::adicionar,&resultado);
            if(!op) return false;
            pa_operation_unref(op);
            solicitou=true;
        }
        if(!resultado.fim) QThread::msleep(2);
    }
    if(resultado.fim<=0 || resultado.itens.isEmpty()) return false;
    for(const auto& item:resultado.itens) lista.append(item);
    return true;
}

std::shared_ptr<EntradaPulse> abrirPulse(const QJsonObject& dispositivo,QAudioFormat& formato) {
    const auto nome=QByteArray::fromBase64(dispositivo.value("id").toString().toLatin1());
    const auto canais=dispositivo.value("canais").toInt();
    const auto hz=dispositivo.value("hz").toInt();
    if(nome.isEmpty() || nome.contains('\0') || canais<1 || canais>PA_CHANNELS_MAX) return {};
    formato.setChannelCount(canais);
    formato.setSampleRate(hz>=8000 && hz<=96000?hz:48000);
    formato.setSampleFormat(QAudioFormat::Float);
    return std::make_shared<Fluxo>(nome,formato);
}
}
