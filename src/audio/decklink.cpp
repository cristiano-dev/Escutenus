// Desktop Video SDK, Linux. A estação de bancada configura a entrada SDI em 1080i59.94.
#include "decklink.h"
#include <DeckLinkAPI.h>
#include <QJsonObject>
#include <QElapsedTimer>
#include <atomic>
#include <mutex>
#include <cstring>
#include <cstdlib>

namespace esc {
namespace {
struct Liberar {
    template<class T> void operator()(T* p) const {p->Release();}
};
template<class T> using Handle=std::unique_ptr<T,Liberar>;
template<class T> Handle<T> consultar(IDeckLink* placa,REFIID iid) {
    void* p=nullptr;
    if(placa->QueryInterface(iid,&p)!=S_OK) return {};
    return Handle<T>(static_cast<T*>(p));
}

class Pacotes final:public IDeckLinkInputCallback {
    std::atomic<ULONG> refs{1};
    std::mutex mutex;
    const int tamanho;
    QByteArray fila;
    bool perda=false;
    BMDTimeValue proximo=-1;
public:
    explicit Pacotes(int canais):tamanho(canais*2) {}
    HRESULT QueryInterface(REFIID iid,void** p) override {
        if(!p) return E_INVALIDARG;
        *p=nullptr;
        if(std::memcmp(&iid,&IID_IDeckLinkInputCallback,sizeof(iid)) &&
           std::memcmp(&iid,&IID_IUnknown,sizeof(iid))) return E_NOINTERFACE;
        *p=static_cast<IDeckLinkInputCallback*>(this);
        AddRef();
        return S_OK;
    }
    ULONG AddRef() override {return ++refs;}
    ULONG Release() override {
        auto n=--refs;
        if(!n) delete this;
        return n;
    }
    HRESULT VideoInputFormatChanged(BMDVideoInputFormatChangedEvents,IDeckLinkDisplayMode*,
                                    BMDDetectedVideoInputFormatFlags) override {
        std::lock_guard lock(mutex);
        perda=true;
        return S_OK;
    }
    HRESULT VideoInputFrameArrived(IDeckLinkVideoInputFrame* video,IDeckLinkAudioInputPacket* audio) override {
        if(!audio || (video && (video->GetFlags()&bmdFrameHasNoInputSource))) return S_OK;
        void* ptr=nullptr;
        BMDTimeValue t=0;
        auto amostras=audio->GetSampleFrameCount();
        if(amostras<=0 || audio->GetBytes(&ptr)!=S_OK || !ptr) return S_OK;
        bool cronometrado=audio->GetPacketTime(&t,48000)==S_OK;
        std::lock_guard lock(mutex);
        if((cronometrado && proximo>=0 && t!=proximo) || fila.size()+amostras*tamanho>24000*tamanho)
            perda=true;
        if(cronometrado) proximo=t+amostras;
        if(!perda) fila.append(static_cast<char*>(ptr),amostras*tamanho);
        return S_OK;
    }
    bool consumir(QByteArray& b) {
        std::lock_guard lock(mutex);
        if(perda) return false;
        int n=3840*tamanho;
        if(fila.size()>=n) {b=fila.left(n);fila.remove(0,n);}
        return true;
    }
};

class Entrada final:public Sdi {
    Handle<IDeckLinkInput> entrada;
    Handle<Pacotes> callback;
    int quantidade;
    QElapsedTimer ultimo;
    bool video=false,audio=false,iniciou=false;
public:
    Entrada(Handle<IDeckLinkInput> input,int canais):
        entrada(std::move(input)),callback(new Pacotes(canais)),quantidade(canais) {
        if(entrada->SetCallback(callback.get())!=S_OK) return;
        video=entrada->EnableVideoInput(bmdModeHD1080i5994,bmdFormat8BitYUV,bmdVideoInputFlagDefault)==S_OK;
        if(!video) return;
        audio=entrada->EnableAudioInput(bmdAudioSampleRate48kHz,bmdAudioSampleType16bitInteger,canais)==S_OK;
        iniciou=audio && entrada->StartStreams()==S_OK;
        ultimo.start();
    }
    ~Entrada() override {
        if(iniciou) entrada->StopStreams();
        entrada->SetCallback(nullptr);
        if(audio) entrada->DisableAudioInput();
        if(video) entrada->DisableVideoInput();
    }
    int canais() const override {return quantidade;}
    bool ler(QByteArray& bloco) override {
        if(!iniciou || !callback->consumir(bloco)) return false;
        if(!bloco.isEmpty()) ultimo.restart();
        return ultimo.elapsed()<2000;
    }
};

template<class F> void percorrer(F callback) {
    Handle<IDeckLinkIterator> iterador(CreateDeckLinkIteratorInstance());
    if(!iterador) return;
    IDeckLink* ptr=nullptr;
    while(iterador->Next(&ptr)==S_OK) {
        Handle<IDeckLink> placa(ptr);
        auto atributos=consultar<IDeckLinkProfileAttributes>(ptr,IID_IDeckLinkProfileAttributes);
        int64_t persistente=0,total=0,suporte=0;
        if(!atributos || atributos->GetInt(BMDDeckLinkPersistentID,&persistente)!=S_OK ||
           atributos->GetInt(BMDDeckLinkVideoIOSupport,&suporte)!=S_OK || !(suporte&bmdDeviceSupportsCapture) ||
           atributos->GetInt(BMDDeckLinkMaximumAudioChannels,&total)!=S_OK || total<2) continue;
        auto id="sdi:"+QString::number(persistente);
        callback(ptr,id,total>=16?16:total>=8?8:2);
    }
}
}
QJsonArray listarSdi() {
    QJsonArray lista;
    percorrer([&](IDeckLink* p,const QString& id,int canais){
        const char* nome=nullptr;
        if(p->GetDisplayName(&nome)!=S_OK) return;
        lista.append(QJsonObject{{"id",id},{"nome",QString::fromUtf8(nome)},{"canais",canais}});
        std::free(const_cast<char*>(nome));
    });
    return lista;
}
std::shared_ptr<Sdi> abrirSdi(const QString& chave) {
    std::shared_ptr<Sdi> resultado;
    percorrer([&](IDeckLink* p,const QString& id,int canais){
        if(chave!=id) return;
        if(auto entrada=consultar<IDeckLinkInput>(p,IID_IDeckLinkInput))
            resultado=std::make_shared<Entrada>(std::move(entrada),canais);
    });
    return resultado;
}
}
