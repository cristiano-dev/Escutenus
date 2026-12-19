#include "estacao.h"
#include "audio/captura.h"
#include "legendas/cea.h"
#include "saida/evertz.h"
#include <QAudioSink>
#include <QCoreApplication>
#include <QDir>
#include <QJsonDocument>
#include <QMediaDevices>
#include <QProcess>
#include <QTimer>
#include <QThreadPool>
#include <QStandardPaths>
#include <map>

namespace esc {
namespace {
struct Execucao {
    QJsonObject op;
    Geracao rota;
    std::unique_ptr<Wav> wav;
    std::shared_ptr<Captura> captura;
    std::unique_ptr<QAudioSink> som;
    QIODevice* altoFalante=nullptr;
    QByteArray tocar;
    Evertz saida;
    Publicacao texto;
    Cea cea;
    QQueue<qint64> envio;
    QVector<qint64> atrasos;
    QString dispositivo;
    int hz=0, canal=0, voz=0, perdas=0;
    bool rapido=false, aberto=false, fim=false, pausa=false, concluido=false;
    qint64 origem=0, amostras=0, inicio=0, pausaEm=0, ultimaTela=0, analisar=0, inferencia=0;
    float nivel=0;
    Execucao(QJsonObject opcoes,QSet<QString>& reservas):op(opcoes),saida(reservas),cea(op) {
        rota.id=op["id"].toString();
        rota.g=op["g"].toInteger()-1;
        rota.iniciar();
        canal=op["canal"].toInt();
        dispositivo=op["dispositivo"].toString();
        rapido=dispositivo.isEmpty() && op["rapido"].toBool();
    }
    qint64 pos() const {return origem+(hz?amostras*1000/hz:0);}
    void prepararSom() {
        if(qEnvironmentVariableIsSet("ESC_SEM_AUDIO_FISICO")) return;
        QAudioFormat formato;
        formato.setSampleRate(hz);
        formato.setChannelCount(1);
        formato.setSampleFormat(QAudioFormat::Float);
        auto d=QMediaDevices::defaultAudioOutput();
        if (d.isNull() || !d.isFormatSupported(formato)) return;
        som=std::make_unique<QAudioSink>(d,formato);
        som->setBufferSize(formato.bytesForDuration(300000));
        altoFalante=som->start();
    }
    void reproduzir() {
        if(altoFalante && !tocar.isEmpty()) {
            auto n=altoFalante->write(tocar);
            if(n>0) tocar.remove(0,n);
        }
    }
};
}

struct Estacao::Interno {
    Estacao* q;
    QString pasta, motor;
    QProcess* processo=nullptr;
    QTimer* timer=nullptr;
    QProcess* gpu=nullptr;
    QProcess* consulta=nullptr;
    bool audioDisponivel=false;
    QHash<QString,QJsonObject> dispositivos;
    void enumerar() {
        if(consulta || qEnvironmentVariableIsSet("ESC_SEM_AUDIO_FISICO")) return;
        // A descoberta de dispositivos de alguns drivers pode não retornar.
        // O processo auxiliar nunca inicia a captura.
        consulta=new QProcess(q);
        auto processoLista=consulta;
        processoLista->setStandardErrorFile(QProcess::nullDevice());
        QObject::connect(processoLista,&QProcess::finished,q,[this,processoLista](int codigo,QProcess::ExitStatus estado){
            const auto lista=QJsonDocument::fromJson(processoLista->readAllStandardOutput());
            audioDisponivel=estado==QProcess::NormalExit && codigo==0 && lista.isArray();
            dispositivos.clear();
            if(audioDisponivel) for(const auto& item:lista.array()) {
                const auto dispositivo=item.toObject();
                dispositivos.insert(dispositivo.value("id").toString(),dispositivo);
            }
            emit q->evento({{"tipo","fontes"},{"lista",lista.array()},{"indisponivel",!audioDisponivel}});
            consulta=nullptr;
            processoLista->deleteLater();
        });
        QObject::connect(processoLista,&QProcess::errorOccurred,q,[this,processoLista](auto erro) {
            if(erro!=QProcess::FailedToStart) return;
            audioDisponivel=false;
            consulta=nullptr;
            processoLista->deleteLater();
            emit q->evento({{"tipo","fontes"},{"indisponivel",true}});
        });
        QTimer::singleShot(5000,processoLista,[processoLista]{
            if(processoLista->state()!=QProcess::NotRunning) processoLista->kill();
        });
        processoLista->start(QCoreApplication::applicationFilePath(),{"--listar-entradas"});
    }
    QThreadPool leitura;
    QMap<QString,QJsonObject> pendentes;
    bool lendo=false;
    qint64 consultarGpu=0;
    void prepararArquivo() {
        if(lendo || pendentes.isEmpty()) return;
        lendo=true;
        auto a=pendentes.take(pendentes.firstKey());
        leitura.start([this,a] {
            QJsonObject r{{"tipo","arquivo"},{"id",a["id"]},{"arquivo",a["arquivo"]},{"canal",a["canal"]}};
            try {
                Wav w(a["arquivo"].toString());
                r["canais"]=w.canais;
                r["duracao"]=w.duracao();
                r["hz"]=w.hz;
                QJsonArray ondas;
                for(float pico:w.envelope(a["canal"].toInt())) ondas.append(pico);
                r["ondas"]=ondas;
            } catch(const std::exception& e) {r["motivo"]=QString::fromUtf8(e.what());}
            QMetaObject::invokeMethod(q,[this,r] {
                emit q->evento(r);
                lendo=false;
                prepararArquivo();
            },Qt::QueuedConnection);
        });
    }

    void amostrarGpu(qint64 agora) {
        // A consulta não pode criar uma chave nula na configuração de reinício.
        const int indice=config.value("gpu").toInt(-1);
        if(indice<0 || !pronto || agora<consultarGpu) return;
        consultarGpu=agora+2000;
        if(!gpu) {
            auto programa=QStandardPaths::findExecutable("nvidia-smi");
            if(programa.isEmpty()) {consultarGpu=agora+60000;return;}
            gpu=new QProcess(q);
            gpu->setProgram(programa);
            gpu->setStandardErrorFile(QProcess::nullDevice());
            QObject::connect(gpu,&QProcess::finished,q,[this](int codigo,QProcess::ExitStatus status){
                auto valores=gpu->readAllStandardOutput().trimmed().split(',');
                if(codigo || status!=QProcess::NormalExit || valores.size()!=2) return;
                bool ok=false, memoria=false;
                int uso=valores[0].toInt(&ok);
                int vram=valores[1].toInt(&memoria);
                if(ok && memoria) emit q->evento({{"tipo","gpu"},{"uso",uso},{"vram",vram}});
            });
        }
        if(gpu->state()!=QProcess::NotRunning) {gpu->kill();return;}
        gpu->setArguments({"-i",QString::number(indice),"--query-gpu=utilization.gpu,memory.used",
                           "--format=csv,noheader,nounits"});
        gpu->start();
    }
    QJsonObject config;
    QElapsedTimer relogio;
    QSet<QString> reservas;
    std::map<QString,std::unique_ptr<Execucao>> ativos;
    std::map<QString,std::weak_ptr<Captura>> fontes;
    std::map<QString,QJsonObject> recuperar;
    bool pronto=false;
    int falhas=0;
    qint64 ram=0, proximo=0;
    double cpu=0;
    Interno(Estacao* estacao,QString modelos,QString programa):q(estacao),pasta(modelos),motor(programa) {
        relogio.start();
        if(motor.isEmpty()) motor=QCoreApplication::applicationDirPath()+"/escutenus-motor";
#ifdef Q_OS_WIN
        if(!motor.endsWith(".exe")) motor+=".exe";
#endif
    }

    void emitir(Execucao& x,QString tipo,QJsonObject dados={}) {
        dados["id"]=x.rota.id;
        dados["g"]=x.rota.g;
        dados["tipo"]=tipo;
        emit q->evento(dados);
    }
    void enviar(Execucao& x, QString tipo,QJsonObject dados={}) {
        dados["id"]=x.rota.id;
        dados["g"]=x.rota.g;
        dados["s"]=x.rota.enviada;
        dados["v"]=1;
        dados["tipo"]=tipo;
        processo->write(QJsonDocument(dados).toJson(QJsonDocument::Compact)+'\n');
    }
    void fechar(const QString& id,QString motivo={},bool repetir=false) {
        auto it=ativos.find(id);
        if(it==ativos.end()) return;
        auto& x=*it->second;
        if(pronto && !x.concluido) enviar(x,"parar");
        x.rota.parar();
        if(repetir) {
            auto op=x.op;
            op["g"]=x.rota.g+1;
            op["enviar"]=false;
            op["pos"]=x.wav?x.analisar:0;
            op["perdas"]=x.perdas;
            recuperar[id]=op;
        }
        emitir(x,"parado",{{"motivo",motivo},{"recuperar",repetir},{"perdas",x.perdas}});
        ativos.erase(it);
    }
    void abrir(QJsonObject op) {
        auto id=op["id"].toString();
        fechar(id);
        auto& x=*(ativos[id]=std::make_unique<Execucao>(op,reservas));
        x.perdas=op["perdas"].toInt();
        if(!pronto) {fechar(id,"Motor indisponível",true);return;}
        try {
            if(x.dispositivo.isEmpty()) {
                x.wav=std::make_unique<Wav>(op["arquivo"].toString());
                x.hz=x.wav->hz;
                x.origem=qBound<qint64>(0,op["pos"].toInteger(),x.wav->duracao());
                x.wav->buscar(x.origem*x.hz/1000);
                if(x.canal<0 || x.canal>=x.wav->canais) throw std::runtime_error("Canal inválido");
                if(!x.rapido && audioDisponivel) x.prepararSom();
            } else {
                if(!audioDisponivel || !dispositivos.contains(x.dispositivo)) {
                    fechar(id,"Dispositivos indisponíveis · nova tentativa em prévia",true);
                    enumerar();
                    return;
                }
                auto& ref=fontes[x.dispositivo];
                x.captura=ref.lock();
                if(!x.captura) {
                    x.captura=std::make_shared<Captura>(dispositivos.value(x.dispositivo));
                    ref=x.captura;
                }
                x.hz=x.captura->formato.sampleRate();
                if(!x.hz || x.canal<0 || x.canal>=x.captura->formato.channelCount()) {
                    auto motivo=x.captura->erro.isEmpty()?QString("Sem sinal"):x.captura->erro;
                    fechar(id,motivo+" · nova tentativa em prévia",true);
                    return;
                }
            }
            if(!x.saida.abrir(op,x.cea.iniciar())) {
                fechar(id,"Destino inválido ou já reservado");
                return;
            }
            x.analisar=x.origem;
            emitir(x,"preparando",{{"semSom",bool(x.wav && !x.rapido && !x.altoFalante)}});
            enviar(x,"abrir",{{"opcoes",op["ia"]}});
        } catch(const std::exception& e) {fechar(id,QString::fromUtf8(e.what()));}
    }

    void mostrar(Execucao& x) {
        auto agora=relogio.elapsed();
        x.ultimaTela=agora;
        auto tempos=x.atrasos;
        std::sort(tempos.begin(),tempos.end());
        auto decorrido=(x.pausa?x.pausaEm:agora)-x.inicio;
        emitir(x,"estado",{{"pos",x.pos()},{"analisado",x.analisar},{"nivel",x.nivel},
              {"voz",x.voz},{"grade",QJsonArray::fromStringList(x.cea.tela())},
              {"fila",x.rota.fila()},{"saida",x.saida.estado()},{"descartes",x.saida.descartes},
              {"pendentes",x.saida.pendentes()},{"conexoes",x.saida.conexoes},
              {"us",x.inferencia},{"ram",ram},{"cpu",cpu},{"p50",tempos.value(tempos.size()/2)},
              {"p95",tempos.value(tempos.size()*95/100)},{"atraso",x.atrasos.value(x.atrasos.size()-1)},
              {"rtf",double(decorrido)/qMax<qint64>(1,x.analisar-x.origem)},{"perdas",x.perdas}});
    }

    void receber(const QJsonObject& r) {
        if(r["v"]!=1) return;
        ram=r["ram"].toInteger();
        cpu=r["cpu"].toDouble();
        if(r["tipo"]=="pronto") {
            pronto=true;
            falhas=0;
            emit q->evento(r);
            return;
        }
        if(r["tipo"]=="erro") {emit q->evento(r);return;}
        auto id=r["id"].toString();
        auto it=ativos.find(id);
        if(it==ativos.end() || it->second->rota.g!=r["g"].toInteger()) return;
        auto& x=*it->second;
        if(r["tipo"]=="aberto") {
            x.aberto=true;
            x.inicio=relogio.elapsed();
            emitir(x,"aberto");
            return;
        }
        if(r["tipo"]!="resultado" || !x.rota.aceitar(r)) {
            fechar(id,"Fluxo recusado pelo motor. Confira os ajustes.");
            return;
        }
        auto agora=relogio.elapsed();
        auto espera=agora-x.envio.dequeue();
        x.inferencia=r["us"].toInteger();
        for(const auto& valor:r["eventos"].toArray()) {
            auto e=valor.toObject();
            x.analisar=x.origem+e["ms"].toInteger();
            auto pontuacao=e["pontuacao"].toString();
            if(!pontuacao.isEmpty()) {
                x.saida.adicionar(x.cea.publicar({pontuacao},true),espera);
                emitir(x,"pontuacao",{{"texto",pontuacao}});
            }
            for(const auto& w:x.texto.aplicar(e,x.origem)) {
                auto atraso=espera+qMax<qint64>(0,x.analisar-w.fim);
                x.atrasos.append(atraso);
                if(x.atrasos.size()>512) x.atrasos.removeFirst();
                x.voz=w.voz;
                x.saida.adicionar(x.cea.publicar(w),atraso);
                emitir(x,"palavra",{{"texto",w.texto},{"troca",w.troca},{"voz",w.voz},
                       {"inicio",w.inicio},{"fim",w.fim},{"final",e["final"]}});
            }
            if(e["final"].toBool()) emitir(x,"fronteira");
        }
        x.concluido=r["fim"].toBool();
        mostrar(x);
    }

    void ciclo() {
        const auto agora=relogio.elapsed();
        amostrarGpu(agora);
        if(pronto && agora>=proximo && !recuperar.empty()) {
            proximo=agora+2000;
            auto tentativas=std::exchange(recuperar,{});
            for(auto& [id,op]:tentativas) abrir(op);
        }
        if(pronto) {
            for(auto& [id,p]:ativos) {
                if(!p->envio.isEmpty() && agora-p->envio.head()>30000) {
                    processo->kill();
                    return;
                }
            }
        }
        QSet<QString> falharam;
        for(auto& [id,ref]:fontes)
            if(auto fonte=ref.lock();fonte && !fonte->consultar()) falharam.insert(id);
        bool ocupado=false;
        for(auto& [id,p]:ativos)
            if(!p->rapido && !p->pausa && p->rota.fila()>0) ocupado=true;
        for(auto it=ativos.begin();it!=ativos.end();) {
            auto& x=*it->second;
            auto id=it++->first;
            x.saida.atualizar();
            if(!x.aberto || x.pausa) continue;
            x.reproduzir();
            if(x.concluido && !x.saida.pendentes() && x.tocar.isEmpty() &&
               (!x.som || x.som->state()!=QAudio::ActiveState)) {
                fechar(id);
                continue;
            }
            if(falharam.contains(x.dispositivo)) {
                ++x.perdas;
                fechar(id,"Sem sinal · reconectando em prévia",true);
                enumerar();
                continue;
            }
            if(agora-x.ultimaTela>120) mostrar(x);
            if(x.fim || processo->bytesToWrite()>4*1024*1024) {
                if(x.captura && !x.captura->dados.isEmpty()) {
                    ++x.perdas;
                    fechar(id,"Fila do motor cheia · retomando em prévia",true);
                }
                continue;
            }
            if(x.rapido && (ocupado || x.rota.fila()>=1)) continue;
            if(x.wav && !x.rapido && x.pos()-x.origem>agora-x.inicio) continue;
            if(x.wav && !x.rapido && x.rota.fila()>=10) {
                // Não acelerar a reprodução para recuperar o período de contrapressão.
                x.inicio=agora-(x.pos()-x.origem);
                continue;
            }
            Bloco bloco;
            try {
                if(x.wav) {
                    bloco=x.wav->ler(x.canal,x.hz*(x.rapido?320:80)/1000);
                    if(x.altoFalante) {
                        x.tocar+=bloco.pcm;
                        if(x.tocar.size()>x.hz*4) {
                            x.tocar.clear();
                            x.altoFalante=nullptr;
                            x.som.reset();
                            emitir(x,"semSom");
                        }
                    }
                } else {
                    if(x.captura->dados.isEmpty()) continue;
                    if(x.rota.fila()>=10) {
                        ++x.perdas;
                        fechar(id,"Sobrecarga · retomando em prévia",true);
                        continue;
                    }
                    bloco=extrair(x.captura->dados,x.captura->formato,x.canal);
                }
            } catch(const std::exception& e) {fechar(id,QString::fromUtf8(e.what()));continue;}
            x.nivel=bloco.pico;
            x.amostras+=bloco.pcm.size()/4;
            ++x.rota.enviada;
            x.envio.enqueue(agora);
            x.fim=bloco.pcm.isEmpty();
            enviar(x,x.fim?"fim":"audio",{{"pcm",QString::fromLatin1(bloco.pcm.toBase64())},{"hz",x.hz}});
        }
    }
    void iniciar() {
        if(!timer) {
            timer=new QTimer(q);
            timer->setTimerType(Qt::PreciseTimer);
            QObject::connect(timer,&QTimer::timeout,q,[this]{ciclo();});
            timer->start(10);
        }
        if(processo) {
            processo->disconnect(q);
            processo->closeWriteChannel();
            if(!processo->waitForFinished(1500)) processo->kill();
            delete processo;
        }
        pronto=false;
        processo=new QProcess(q);
        processo->setStandardErrorFile(QProcess::nullDevice());
        QObject::connect(processo,&QProcess::readyReadStandardOutput,q,[this]{
            while(processo->canReadLine()) receber(QJsonDocument::fromJson(processo->readLine()).object());
        });
        QObject::connect(processo,&QProcess::errorOccurred,q,[this](auto erro){
            if(erro==QProcess::FailedToStart)
                emit q->evento({{"tipo","erro"},{"motivo","Executável do motor indisponível"}});
        });
        QObject::connect(processo,&QProcess::finished,q,[this]{
            pronto=false;
            while(!ativos.empty()) fechar(ativos.begin()->first,"Motor interrompido",true);
            emit q->evento({{"tipo","offline"}});
            if(++falhas<=3) QTimer::singleShot(1500,q,[this]{if(!pronto) iniciar();});
        });
        processo->start(motor,{pasta,QString::fromUtf8(QJsonDocument(config).toJson(QJsonDocument::Compact))});
    }
};

Estacao::Estacao(QString pasta,QString motor):d(std::make_unique<Interno>(this,pasta,motor)) {}
Estacao::~Estacao() {
    d->leitura.waitForDone();
    if(d->consulta) {
        d->consulta->disconnect(this);
        if(d->consulta->state()!=QProcess::NotRunning) {
            d->consulta->kill();
            d->consulta->waitForFinished(1000);
        }
    }
    if(d->gpu) {
        d->gpu->disconnect(this);
        if(d->gpu->state()!=QProcess::NotRunning) d->gpu->kill();
    }
    if(d->processo) {
        d->processo->disconnect(this);
        d->processo->closeWriteChannel();
        if(!d->processo->waitForFinished(2500)) d->processo->kill();
    }
}
void Estacao::comando(QJsonObject a) {
    auto tipo=a["tipo"].toString(),id=a["id"].toString();
    if(tipo=="motor") {
        while(!d->ativos.empty()) d->fechar(d->ativos.begin()->first,"Recarregando motor",true);
        d->config=a["config"].toObject();
        d->falhas=0;
        d->iniciar();
    } else if(tipo=="fontes") d->enumerar();
    else if(tipo=="arquivo") {
        d->pendentes[id]=a;
        d->prepararArquivo();
    } else if(tipo=="iniciar") {
        d->recuperar.erase(id);
        d->abrir(a);
    } else if(tipo=="parar") {
        d->recuperar.erase(id);
        d->fechar(id);
    } else if(tipo=="previa" && d->ativos.contains(id)) {
        auto& x=*d->ativos.at(id);
        x.saida.desligar();
    } else if(tipo=="pausa" && d->ativos.contains(id)) {
        auto& x=*d->ativos.at(id);
        if(!x.wav || !x.aberto) return;
        x.pausa=!x.pausa;
        if(x.pausa) {
            x.pausaEm=d->relogio.elapsed();
            if(x.som) x.som->suspend();
        } else {
            x.inicio+=d->relogio.elapsed()-x.pausaEm;
            if(x.som) x.som->resume();
        }
        d->emitir(x,"pausa",{{"pausa",x.pausa}});
    }
}
}
