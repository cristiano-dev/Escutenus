#include "audio/audio.h"
#include "audio/fila_sdi.h"
#include <QtTest>

using namespace esc;

class AudioSdi:public QObject {
    Q_OBJECT
private slots:
    void canais() {
        for(int n:{2,8,16}) {
            FilaSdi fila(n);
            QByteArray quadro(2*n,0);
            quadro[1]=32;
            quadro[2*n-1]=char(192);
            auto pacote=quadro.repeated(1602);
            QByteArray bloco;
            // Quadros de vídeo 29,97 Hz com quantidades alternadas de amostras.
            fila.receber(pacote.constData(),1602,0);
            fila.receber(pacote.constData(),1601,1602);
            QVERIFY(fila.consumir(bloco));
            QVERIFY(bloco.isEmpty());
            fila.receber(pacote.constData(),1602,3203);
            pacote.fill(0);
            QVERIFY(fila.consumir(bloco));
            QCOMPARE(bloco.size(),3840*2*n);
            QCOMPARE(extrair(bloco,n,0,16,false).pico,0.25f);
            QCOMPARE(extrair(bloco,n,n-1,16,false).pico,0.5f);
            if(n>2) QCOMPARE(extrair(bloco,n,1,16,false).pico,0.f);
            auto resto=quadro.repeated(2875);
            fila.receber(resto.constData(),2875,4805);
            QVERIFY(fila.consumir(bloco));
            QCOMPARE(bloco,quadro.repeated(3840));
            QVERIFY(fila.consumir(bloco));
            QVERIFY(bloco.isEmpty());
        }
    }
    void descontinuidade() {
        QByteArray pcm(24000*4,0),bloco;
        FilaSdi salto(2);
        salto.receber(pcm.constData(),3840,0);
        salto.receber(pcm.constData(),80,4000);
        QVERIFY(!salto.consumir(bloco));
        QVERIFY(bloco.isEmpty());
        FilaSdi cheia(2);
        cheia.receber(pcm.constData(),24000,std::nullopt);
        cheia.receber(pcm.constData(),1,std::nullopt);
        QVERIFY(!cheia.consumir(bloco));
        FilaSdi formato(2);
        formato.interromper();
        QVERIFY(!formato.consumir(bloco));
    }
};
QTEST_GUILESS_MAIN(AudioSdi)
#include "sdi.moc"
