// Liga a Estacao de produção a uma fonte estéreo controlada e a um processo de eco.
// Nenhum dispositivo físico é consultado ou aberto.
#include "app/estacao.h"
#include "audio/captura.h"
#include <QtTest>
#include <QProcess>
#include <iostream>

namespace {
int aquisicoes=0;
bool conectado=true;
int eco() {
    auto emitir=[](QJsonObject m) {
        m["v"]=1;
        std::cout<<QJsonDocument(m).toJson(QJsonDocument::Compact).constData()<<std::endl;
    };
    emitir({{"tipo","pronto"}});
    std::string linha;
    while(std::getline(std::cin,linha)) {
        auto m=QJsonDocument::fromJson(QByteArray::fromStdString(linha)).object();
        QJsonObject r{{"id",m["id"]},{"g",m["g"]},{"s",m["s"]}};
        if(m["tipo"]=="abrir") r["tipo"]="aberto";
        else if(m["tipo"]=="parar") r["tipo"]="parado";
        else {
            r["tipo"]="resultado";
            r["eventos"]=QJsonArray();
        }
        emitir(r);
    }
    return 0;
}
}

namespace esc {
Captura::Captura(const QJsonObject& dispositivo) {
    if(dispositivo.value("id")!="sdi:42" || dispositivo.value("canais")!=2) return;
    ++aquisicoes;
    formato.setSampleRate(48000);
    formato.setChannelCount(2);
    formato.setSampleFormat(QAudioFormat::Int16);
}
bool Captura::consultar() {
    if(!conectado) return false;
    dados=QByteArray::fromHex("002000c0").repeated(3840);
    return true;
}
}

class Compartilhamento:public QObject {
    Q_OBJECT
private slots:
    void reinicioMotor() {
        esc::Estacao controle("simulado",QCoreApplication::applicationFilePath());
        int partidas=0, quedas=0;
        connect(&controle,&esc::Estacao::evento,this,[&](QJsonObject m){
            if(m["tipo"]=="pronto") ++partidas;
            if(m["tipo"]=="offline") ++quedas;
        });
        controle.comando({{"tipo","motor"}});
        QTRY_COMPARE(partidas,1);
        auto motor=controle.findChild<QProcess*>();
        QVERIFY(motor && motor->state()==QProcess::Running);
        const auto argumentos=motor->arguments();
        QTest::qWait(50); // permite a consulta periódica dos recursos
        motor->kill();
        QTRY_COMPARE(quedas,1);
        QTRY_COMPARE_WITH_TIMEOUT(partidas,2,6000);
        auto novo=controle.findChild<QProcess*>();
        QVERIFY(novo && novo->state()==QProcess::Running);
        QCOMPARE(novo->arguments(),argumentos);
    }
    void duasRotas() {
        esc::Estacao controle("simulado",QCoreApplication::applicationFilePath());
        bool pronto=false,listado=false;
        QMap<QString,double> nivel;
        QMap<QString,int> geracoes;
        QSet<QString> perdas;
        int blocosB=0;
        connect(&controle,&esc::Estacao::evento,this,[&](QJsonObject e){
            auto id=e["id"].toString();
            if(e["tipo"]=="pronto") pronto=true;
            if(e["tipo"]=="fontes") listado=e["lista"].toArray().size()==2;
            // Ao reconectar, o primeiro estado pode anteceder o primeiro bloco.
            if(e["tipo"]=="estado" && e["pos"].toInteger()>0) {
                if(id=="B") ++blocosB;
                nivel[id]=e["nivel"].toDouble();
                geracoes[id]=e["g"].toInt();
            }
            if(e["tipo"]=="parado" && e["recuperar"].toBool()) perdas.insert(id);
        });
        controle.comando({{"tipo","motor"}});
        controle.comando({{"tipo","fontes"}});
        QTRY_VERIFY(pronto && listado);
        QCOMPARE(aquisicoes,0);
        auto abrir=[&](QString id,int canal) {
            controle.comando({{"tipo","iniciar"},{"id",id},{"g",1},{"dispositivo","sdi:42"},{"canal",canal}});
        };
        abrir("A",0);
        abrir("B",1);
        QTRY_COMPARE(nivel.value("A"),.25);
        QTRY_COMPARE(nivel.value("B"),.50);
        QCOMPARE(aquisicoes,1);
        conectado=false;
        QTRY_COMPARE(perdas.size(),2);
        conectado=true;
        QTRY_VERIFY_WITH_TIMEOUT(geracoes.value("A")>=2 && geracoes.value("B")>=2,7000);
        QCOMPARE(nivel.value("A"),.25);
        QCOMPARE(nivel.value("B"),.50);
        int abertas=aquisicoes;
        controle.comando({{"tipo","parar"},{"id","A"}});
        auto antes=blocosB;
        QTRY_VERIFY(blocosB>antes);
        QCOMPARE(aquisicoes,abertas);
        controle.comando({{"tipo","parar"},{"id","B"}});
    }
};

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    if(app.arguments().value(1)=="--listar-entradas") {
        std::cout<<R"([{"id":"outra","canais":1},{"id":"sdi:42","canais":2}])"<<std::endl;
        return 0;
    }
    if(app.arguments().value(1)=="simulado") return eco();
    qunsetenv("ESC_SEM_AUDIO_FISICO");
    Compartilhamento teste;
    return QTest::qExec(&teste,argc,argv);
}
#include "captura.moc"
