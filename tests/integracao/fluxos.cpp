#include "app/estacao.h"
#include "sessoes/sessao.h"
#include <QtTest>
#include <QProcess>
#include <QJsonDocument>

using namespace esc;
class Fluxos:public QObject {
    Q_OBJECT
private slots:
    void canaisERecuperacao() {
        qputenv("ESC_SEM_AUDIO_FISICO","1");
        QElapsedTimer tempo;
        tempo.start();
        auto pasta=qEnvironmentVariable("ESC_RESULTADO");
        Estacao controle(qEnvironmentVariable("ESC_MODELOS"));
        bool pronto=false,interrompido=false;
        int carga=0, retomadas=0;
        QMap<QString,QStringList> textos;
        QMap<QString,qint64> abertas;
        QSet<QString> fim;
        QString falha;
        QFile esq(pasta+"/esquerda.jsonl"),dir(pasta+"/direita.jsonl");
        QVERIFY(esq.open(QFile::WriteOnly) && dir.open(QFile::WriteOnly));
        connect(&controle,&Estacao::evento,this,[&](QJsonObject e){
            auto tipo=e["tipo"].toString(), id=e["id"].toString();
            if(tipo=="pronto" || tipo=="aberto" || tipo=="offline" || tipo=="parado" || tipo=="erro")
                qInfo()<<tempo.elapsed()<<"ms"<<tipo<<id<<e["g"].toInteger()<<e["motivo"].toString();
            if(tipo=="pronto") {pronto=true;++carga;}
            if(tipo=="erro") falha=e["motivo"].toString();
            if(tipo=="offline") interrompido=true;
            if(tipo=="aberto") abertas[id]=e["g"].toInteger();
            if(tipo=="parado" && !e["recuperar"].toBool()) {
                if(!e["motivo"].toString().isEmpty()) falha=e["motivo"].toString();
                if(e["g"]==1 || e["g"]==4) fim.insert(id);
            }
            if(tipo=="palavra" || tipo=="pontuacao") {
                (id=="A"?esq:dir).write(QJsonDocument(e).toJson(QJsonDocument::Compact)+'\n');
                if(tipo=="pontuacao") {
                    if(e["g"].toInteger()==1) {
                        if(textos[id].isEmpty()) falha="Pontuação sem palavra anterior";
                        else textos[id].last()+=e["texto"].toString();
                    }
                    return;
                }
                if(e["g"].toInteger()==1) textos[id]<<e["texto"].toString();
                if(id=="A" && e["g"].toInteger()>=3) {
                    if(e["inicio"].toInteger()<5400) falha="Resultado anterior à busca";
                    if(e["g"].toInteger()==4) ++retomadas;
                }
            }
        });
        auto iniciar=[&](QString id,int canal,qint64 g,qint64 origem=0){
            controle.comando({{"tipo","iniciar"},{"arquivo",pasta+"/fontes/estereo.wav"},
                {"id",id},{"g",g},{"pos",origem},{"canal",canal},{"rapido",true},
                {"ia",QJsonObject{{"language_code","en-US"}}}});
        };
        QJsonObject referencia{{"rnnt_right_context",1},{"chunk",13},{"fifo",80},{"spkcache",264}};
        controle.comando({{"tipo","motor"},{"config",referencia}});
        QTRY_VERIFY_WITH_TIMEOUT(pronto,30000);
        iniciar("A",0,1);
        iniciar("B",1,1);
        QTRY_VERIFY_WITH_TIMEOUT(fim.size()==2,150000);
        QVERIFY2(falha.isEmpty(),qPrintable(falha));
        for(auto id:QStringList{"A","B"}) {
            QFile ref(pasta+"/a/"+id+"-3.jsonl");
            QVERIFY(ref.open(QFile::ReadOnly));
            QStringList esperado;
            while(!ref.atEnd()) {
                const auto e=QJsonDocument::fromJson(ref.readLine()).object();
                if(!e["pontuacao"].toString().isEmpty()) {
                    QVERIFY(!esperado.isEmpty());
                    esperado.last()+=e["pontuacao"].toString();
                }
                if(e["final"].toBool()) for(auto w:e["palavras"].toArray()) esperado<<w.toArray().at(0).toString();
            }
            qInfo()<<id<<"itens do canal"<<textos[id].size()<<"iguais à referência"<<(esperado==textos[id]);
            QVERIFY(esperado==textos[id]);
        }
        fim.clear();
        iniciar("A",0,2);
        QTRY_COMPARE_WITH_TIMEOUT(abertas.value("A"),2,5000);
        iniciar("A",0,3,5400);
        QTRY_COMPARE_WITH_TIMEOUT(abertas.value("A"),3,5000);
        auto motor=controle.findChild<QProcess*>();
        QVERIFY(motor && motor->state()==QProcess::Running);
        motor->kill();
        QTRY_VERIFY_WITH_TIMEOUT(interrompido,5000);
        QTRY_VERIFY_WITH_TIMEOUT(carga==2 || !falha.isEmpty(),45000);
        QVERIFY2(falha.isEmpty(),qPrintable(falha));
        QTRY_COMPARE_WITH_TIMEOUT(abertas.value("A"),4,10000);
        QTRY_VERIFY_WITH_TIMEOUT(fim.contains("A"),60000);
        QVERIFY2(falha.isEmpty(),qPrintable(falha));
        QVERIFY(retomadas>0);
    }
};
QTEST_GUILESS_MAIN(Fluxos)
#include "fluxos.moc"
