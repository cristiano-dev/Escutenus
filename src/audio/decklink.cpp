#include "decklink.h"
#include "fila_sdi.h"
#include <QJsonObject>
#include <QElapsedTimer>
#include <atomic>
#include <cstring>
#include <cstdlib>
#ifdef Q_OS_WIN
#include <windows.h>
#import ESC_DECKLINK_TLB raw_interfaces_only raw_native_types no_implementation named_guids rename_namespace("bmd")
#else
#include <DeckLinkAPI.h>
#endif

namespace esc {
namespace {
#ifdef Q_OS_WIN
using namespace bmd;
using BMDTimeValue=__int64;
using BMDDisplayMode=_BMDDisplayMode;
using BMDVideoInputFormatChangedEvents=_BMDVideoInputFormatChangedEvents;
using BMDDetectedVideoInputFormatFlags=_BMDDetectedVideoInputFormatFlags;
using Indicador=long;
#else
using Indicador=bool;
#endif

struct Liberar {
    template<class T> void operator()(T* p) const {p->Release();}
};
template<class T> using Handle=std::unique_ptr<T,Liberar>;
template<class T> Handle<T> consultar(IDeckLink* placa,REFIID iid) {
    void* p=nullptr;
    if(placa->QueryInterface(iid,&p)!=S_OK) return {};
    return Handle<T>(static_cast<T*>(p));
}

// A enumeração e a captura podem executar em processos e threads diferentes.
// Os objetos da placa devem ser liberados antes da saída do apartamento COM.
class Driver {
#ifdef Q_OS_WIN
    const HRESULT estado=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
#endif
public:
    Driver()=default;
    Driver(const Driver&)=delete;
    Driver& operator=(const Driver&)=delete;
    ~Driver() {
#ifdef Q_OS_WIN
        if(SUCCEEDED(estado)) CoUninitialize();
#endif
    }
    Handle<IDeckLinkIterator> iterador() const {
#ifdef Q_OS_WIN
        if(FAILED(estado) && estado!=RPC_E_CHANGED_MODE) return {};
        IDeckLinkIterator* it=nullptr;
        if(FAILED(CoCreateInstance(CLSID_CDeckLinkIterator,nullptr,CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&it)))) return {};
        return Handle<IDeckLinkIterator>(it);
#else
        return Handle<IDeckLinkIterator>(CreateDeckLinkIteratorInstance());
#endif
    }
};

QString nomePlaca(IDeckLink* placa) {
#ifdef Q_OS_WIN
    BSTR nome=nullptr;
    if(placa->GetDisplayName(&nome)!=S_OK || !nome) return {};
    std::unique_ptr<OLECHAR,decltype(&SysFreeString)> texto(nome,SysFreeString);
    return QString::fromWCharArray(texto.get(),SysStringLen(nome));
#else
    const char* nome=nullptr;
    if(placa->GetDisplayName(&nome)!=S_OK || !nome) return {};
    std::unique_ptr<char,decltype(&std::free)> texto(const_cast<char*>(nome),std::free);
    return QString::fromUtf8(texto.get());
#endif
}

class Pacotes final:public IDeckLinkInputCallback {
    std::atomic<ULONG> refs{1};
    const BMDDisplayMode modo;
public:
    FilaSdi fila;
    Pacotes(int canais,BMDDisplayMode modo):modo(modo),fila(canais) {}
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
    HRESULT VideoInputFormatChanged(BMDVideoInputFormatChangedEvents,IDeckLinkDisplayMode* novo,
                                    BMDDetectedVideoInputFormatFlags) override {
        // O driver também anuncia o modo inicial. Mudanças reais exigem reabertura.
        if(novo && novo->GetDisplayMode()!=modo) fila.interromper();
        return S_OK;
    }
    HRESULT VideoInputFrameArrived(IDeckLinkVideoInputFrame* video,IDeckLinkAudioInputPacket* audio) override {
        if(!audio || (video && (video->GetFlags()&bmdFrameHasNoInputSource))) return S_OK;
        void* ptr=nullptr;
        BMDTimeValue t=0;
        auto amostras=audio->GetSampleFrameCount();
        if(amostras<=0) return S_OK;
        if(audio->GetBytes(&ptr)!=S_OK || !ptr) {
            fila.interromper();
            return S_OK;
        }
        std::optional<qint64> inicio;
        if(audio->GetPacketTime(&t,48000)==S_OK) inicio=t;
        fila.receber(ptr,amostras,inicio);
        return S_OK;
    }
};

class Entrada final:public Sdi {
    std::shared_ptr<Driver> driver;
    Handle<IDeckLinkInput> entrada;
    Handle<Pacotes> callback;
    int quantidade;
    QElapsedTimer ultimo;
    bool video=false,audio=false,iniciou=false;
public:
    Entrada(std::shared_ptr<Driver> biblioteca,Handle<IDeckLinkInput> input,int canais,BMDDisplayMode modo):
        driver(std::move(biblioteca)),entrada(std::move(input)),callback(new Pacotes(canais,modo)),quantidade(canais) {}
    QString iniciar(BMDDisplayMode modo,bool detectar) {
        if(entrada->SetCallback(callback.get())!=S_OK) return "Falha ao registrar a captura DeckLink";
        auto flags=detectar?bmdVideoInputEnableFormatDetection:bmdVideoInputFlagDefault;
        video=entrada->EnableVideoInput(modo,bmdFormat8BitYUV,flags)==S_OK;
        if(!video) return "Não foi possível abrir o vídeo SDI. Confira o formato e o uso da placa";
        audio=entrada->EnableAudioInput(bmdAudioSampleRate48kHz,bmdAudioSampleType16bitInteger,quantidade)==S_OK;
        if(!audio) return "Não foi possível abrir o áudio SDI a 48 kHz";
        iniciou=entrada->StartStreams()==S_OK;
        if(!iniciou) return "Falha ao iniciar a captura DeckLink";
        ultimo.start();
        return {};
    }
    ~Entrada() override {
        if(iniciou) entrada->StopStreams();
        entrada->SetCallback(nullptr);
        if(audio) entrada->DisableAudioInput();
        if(video) entrada->DisableVideoInput();
    }
    int canais() const override {return quantidade;}
    bool ler(QByteArray& bloco) override {
        if(!iniciou || !callback->fila.consumir(bloco)) return false;
        if(!bloco.isEmpty()) ultimo.restart();
        return ultimo.elapsed()<2000;
    }
};

template<class F> void percorrer(const Driver& driver,F callback) {
    auto iterador=driver.iterador();
    if(!iterador) return;
    IDeckLink* ptr=nullptr;
    while(iterador->Next(&ptr)==S_OK) {
        Handle<IDeckLink> placa(ptr);
        auto atributos=consultar<IDeckLinkProfileAttributes>(ptr,IID_IDeckLinkProfileAttributes);
        int64_t persistente=0,total=0,suporte=0,conexoes=0;
        if(!atributos || atributos->GetInt(BMDDeckLinkPersistentID,&persistente)!=S_OK ||
           atributos->GetInt(BMDDeckLinkVideoIOSupport,&suporte)!=S_OK || !(suporte&bmdDeviceSupportsCapture) ||
           atributos->GetInt(BMDDeckLinkMaximumAudioChannels,&total)!=S_OK || total<2 ||
           (atributos->GetInt(BMDDeckLinkVideoInputConnections,&conexoes)==S_OK && !(conexoes&bmdVideoConnectionSDI)) ||
           (atributos->GetInt(BMDDeckLinkAudioInputConnections,&conexoes)==S_OK && !(conexoes&bmdAudioConnectionEmbedded))) continue;
        auto id="sdi:"+QString::number(persistente);
        if(callback(ptr,atributos.get(),id,total>=16?16:total>=8?8:2)) break;
    }
}
}
QJsonArray listarSdi() {
    QJsonArray lista;
    Driver driver;
    percorrer(driver,[&](IDeckLink* p,IDeckLinkProfileAttributes*,const QString& id,int canais){
        const auto nome=nomePlaca(p);
        if(!nome.isEmpty()) lista.append(QJsonObject{{"id",id},{"nome",nome},{"canais",canais}});
        return false;
    });
    return lista;
}
std::shared_ptr<Sdi> abrirSdi(const QString& chave,QString& erro) {
    auto driver=std::make_shared<Driver>();
    std::shared_ptr<Sdi> resultado;
    erro="Entrada SDI indisponível";
    percorrer(*driver,[&](IDeckLink* p,IDeckLinkProfileAttributes* atributos,const QString& id,int canais){
        if(chave!=id) return false;
        int64_t valor=0;
        auto modo=bmdModeHD1080i5994;
        if(auto estado=consultar<IDeckLinkStatus>(p,IID_IDeckLinkStatus)) {
            if(estado->GetInt(bmdDeckLinkStatusBusy,&valor)==S_OK && (valor&bmdDeviceCaptureBusy)) {
                erro="Entrada DeckLink em uso";
                return true;
            }
            if(estado->GetInt(bmdDeckLinkStatusDetectedVideoInputMode,&valor)==S_OK &&
               valor && valor!=bmdModeUnknown) modo=static_cast<BMDDisplayMode>(valor);
        }
        // Evite alterar a configuração global da placa usada por outros aplicativos.
        if(auto config=consultar<IDeckLinkConfiguration>(p,IID_IDeckLinkConfiguration)) {
            if((config->GetInt(bmdDeckLinkConfigVideoInputConnection,&valor)==S_OK && valor!=bmdVideoConnectionSDI) ||
               (config->GetInt(bmdDeckLinkConfigAudioInputConnection,&valor)==S_OK && valor!=bmdAudioConnectionEmbedded)) {
                erro="Selecione SDI e áudio embutido no Desktop Video Setup";
                return true;
            }
        }
        Indicador detectar=0;
        atributos->GetFlag(BMDDeckLinkSupportsInputFormatDetection,&detectar);
        if(auto entrada=consultar<IDeckLinkInput>(p,IID_IDeckLinkInput)) {
            auto fonte=std::make_shared<Entrada>(driver,std::move(entrada),canais,modo);
            erro=fonte->iniciar(modo,detectar!=0);
            if(erro.isEmpty()) resultado=std::move(fonte);
        }
        return true;
    });
    return resultado;
}
}
