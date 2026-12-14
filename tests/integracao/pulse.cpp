#include "audio/captura.h"
#include <QtTest>

class Monitor:public QObject {
    Q_OBJECT
private slots:
    void estereo() {
        // Este teste é executado somente no servidor virtual privado do controlador.
        QVERIFY(qgetenv("PULSE_SERVER").startsWith("unix:/tmp/escutenus-pulse-"));
        const auto fontes=esc::dispositivos();
        QJsonObject dispositivo;
        for(const auto& fonte:fontes) {
            const auto d=fonte.toObject();
            if(QByteArray::fromBase64(d.value("id").toString().toLatin1())=="esc_teste.monitor")
                dispositivo=d;
        }
        QCOMPARE(dispositivo.value("backend").toString(),"pulse");
        QVERIFY(dispositivo.value("monitor").toBool());
        QCOMPARE(dispositivo.value("canais").toInt(),2);
        esc::Captura captura(dispositivo);
        QCOMPARE(captura.formato.channelCount(),2);
        QElapsedTimer tempo;
        tempo.start();
        int blocos=0;
        while(tempo.elapsed()<4500 && blocos<3) {
            QVERIFY(captura.consultar());
            if(!captura.dados.isEmpty()) {
                auto l=esc::extrair(captura.dados,captura.formato,0);
                auto r=esc::extrair(captura.dados,captura.formato,1);
                if(l.pico>.23 && l.pico<.27 && r.pico>.48 && r.pico<.52) ++blocos;
            }
            QTest::qWait(10);
        }
        QCOMPARE(blocos,3);
    }
};
QTEST_GUILESS_MAIN(Monitor)
#include "pulse.moc"
