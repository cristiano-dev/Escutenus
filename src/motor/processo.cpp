#include "motor/nemo/adaptador.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonDocument>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <iostream>
#include <map>
#include <mutex>
#include <thread>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <fcntl.h>
#include <io.h>
#else
#include <unistd.h>
#endif

namespace {
qint64 memoria() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS p{};
    return GetProcessMemoryInfo(GetCurrentProcess(), &p, sizeof(p)) ? p.WorkingSetSize : -1;
#else
    QFile f("/proc/self/statm");
    if (!f.open(QFile::ReadOnly)) return -1;
    return f.readLine().split(' ').value(1).toLongLong()*sysconf(_SC_PAGESIZE);
#endif
}

void enviar(QJsonObject msg) {
    static std::mutex saida;
    msg["v"] = 1;
    msg["ram"] = memoria();
    const auto dados = QJsonDocument(msg).toJson(QJsonDocument::Compact);
    std::lock_guard lock(saida);
    std::cout << dados.constData() << '\n' << std::flush;
}

QJsonObject resposta(const QJsonObject& m, QString tipo) {
    return {{"id",m["id"]},{"g",m["g"]},{"s",m["s"]},{"tipo",tipo}};
}

struct Sessao {
    std::mutex mutex;
    std::condition_variable acordar;
    std::deque<QJsonObject> fila;
    bool cancelar = false;
    bool fechando = false;
    std::atomic_bool terminou{};
    qint64 geracao, proxima = 1;
    std::jthread dono;

    Sessao(esc::Motor& motor, const QJsonObject& inicio) :
        geracao(inicio["g"].toInteger()), dono([this,&motor,inicio] {
        auto msg = inicio;
        try {
            auto fluxo = motor.abrir(msg["opcoes"].toObject());
            auto pronta = resposta(msg,"aberto");
            pronta["motor"] = motor.identidade();
            enviar(pronta);
            while (true) {
                std::unique_lock lock(mutex);
                acordar.wait(lock,[this]{return cancelar || !fila.empty();});
                if (cancelar) break;
                msg = std::move(fila.front());
                fila.pop_front();
                auto r = resposta(msg,"resultado");
                r["fila"] = int(fila.size());
                lock.unlock();
                QElapsedTimer t;
                t.start();
                bool fim = msg["tipo"]=="fim";
                QByteArray pcm = QByteArray::fromBase64(msg["pcm"].toString().toLatin1(),
                                                       QByteArray::AbortOnBase64DecodingErrors);
                if (!fim && (pcm.isEmpty() || pcm.size()>384000))
                    throw std::invalid_argument("Áudio inválido.");
                r["eventos"] = fluxo(pcm,msg["hz"].toInt(16000),fim);
                r["us"] = t.nsecsElapsed()/1000;
                r["fim"] = fim;
                if (fim) fluxo = {};
                enviar(r);
                if (fim) break;
            }
        } catch (const std::exception&) {
            enviar(resposta(msg,"falha"));
        }
        terminou = true;
    }) {}
    void parar() {
        std::lock_guard lock(mutex);
        cancelar = true;
        acordar.notify_one();
    }
    ~Sessao() { parar(); }
    bool adicionar(const QJsonObject& msg) {
        std::lock_guard lock(mutex);
        if (fechando || terminou || cancelar || fila.size()>=12 || msg["s"].toInteger()!=proxima)
            return false;
        ++proxima;
        fechando = msg["tipo"]=="fim";
        fila.push_back(msg);
        acordar.notify_one();
        return true;
    }
};
}

int main(int argc, char** argv) {
    QCoreApplication app(argc,argv);
#ifdef _WIN32
    _setmode(_fileno(stdin),_O_BINARY);
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    const auto args = app.arguments();
    if (args.size()<2) return 2;
    try {
        esc::Motor motor(args.at(1), QJsonDocument::fromJson(args.value(2).toUtf8()).object());
        enviar({{"tipo","pronto"},{"motor",motor.identidade()}});
        std::map<QString,std::unique_ptr<Sessao>> ativos;
        std::vector<std::unique_ptr<Sessao>> antigos;
        QFile entrada;
        if (!entrada.open(stdin,QIODevice::ReadOnly)) return 2;
        while (true) {
            auto linha = entrada.readLine(600000);
            if (linha.isEmpty()) break;
            if (!linha.endsWith('\n')) return 3;
            auto m = QJsonDocument::fromJson(linha).object();
            auto id = m["id"].toString();
            auto tipo = m["tipo"].toString();
            auto g = m["g"].toInteger();
            std::erase_if(antigos,[](auto& p){return p->terminou.load();});
            std::erase_if(ativos,[](auto& p){return p.second->terminou.load();});
            if (m["v"]!=1 || id.isEmpty() || id.size()>64 || g<=0) return 4;
            auto i = ativos.find(id);
            if (tipo=="abrir" && m["s"]==0 && i==ativos.end() && ativos.size()+antigos.size()<64) {
                ativos[id] = std::make_unique<Sessao>(motor,m);
            } else if (i!=ativos.end() && i->second->geracao==g && tipo=="parar") {
                i->second->parar();
                antigos.push_back(std::move(i->second));
                ativos.erase(i);
                enviar(resposta(m,"parado"));
            } else if (i==ativos.end() || i->second->geracao!=g ||
                       (tipo!="audio" && tipo!="fim") || !i->second->adicionar(m)) {
                enviar(resposta(m,"recusado"));
            }
        }
    } catch(const std::exception& e) {
        enviar({{"tipo","erro"},{"motivo",QString::fromUtf8(e.what())}});
        return 1;
    }
}
