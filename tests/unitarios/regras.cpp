#include "audio/audio.h"
#include "legendas/cea.h"
#include "saida/evertz.h"
#include <QtTest>
#include <QTcpServer>
#include <bit>

using namespace esc;
class Regras:public QObject {
    Q_OBJECT
private slots:
    void geracoes() {
        Geracao g{"a"};
        g.iniciar();
        ++g.enviada;
        QJsonObject r{{"id","a"},{"g",1},{"s",1},{"v",1}};
        QVERIFY(g.aceitar(r));
        QVERIFY(!g.aceitar(r));
        g.parar();
        QVERIFY(!g.aceitar(r));
        g.iniciar();
        ++g.enviada;
        QVERIFY(!g.aceitar(r));
        r["g"]=2;
        r["id"]="b";
        QVERIFY(!g.aceitar(r));
        r["id"]="a";
        QVERIFY(g.aceitar(r));
        auto copia=nova("Cópia",{{"id","a"},{"host","localhost"},{"enviar",true},{"largura",30}});
        QVERIFY(copia["id"]!="a" && !copia.contains("enviar") && !copia.contains("host"));
        QCOMPARE(copia["largura"].toInt(),30);
    }
    void cadencia() {
        for(bool conhecida:{true,false}) {
            Publicacao p;
            QJsonArray atual;
            int quantidade=0,trocas=0;
            QList<int> instantes;
            int passo=0;
            for(int voz:{1,1,0,2,2,1}) {
                atual.append(QJsonArray{QString::number(passo),passo*100,passo*100+80,conhecida?voz:0});
                auto palavras=p.aplicar({{"palavras",atual}});
                for(auto& w:palavras) {
                    QCOMPARE(w.texto,QString::number(quantidade++));
                    trocas+=w.troca;
                    instantes<<passo;
                }
                ++passo;
            }
            auto fim=p.aplicar({{"palavras",atual},{"final",true}});
            QCOMPARE(fim.size(),1);
            QCOMPARE(fim.first().texto,"5");
            QCOMPARE(trocas+fim.first().troca,conhecida?2:0);
            QCOMPARE(instantes,QList<int>({1,2,3,4,5}));
        }
    }
    void canais() {
        QByteArray dados=QByteArray::fromHex("004000800000ff7f");
        auto l=extrair(dados,2,0,16,false);
        auto r=extrair(dados,2,1,16,false);
        QCOMPARE(l.pico,.5f);
        QCOMPARE(r.pico,1.f);
        QVERIFY_EXCEPTION_THROWN(extrair(dados,2,2,16,false),std::runtime_error);
        QTemporaryFile f;
        QVERIFY(f.open());
        f.write(QByteArray::fromHex("524946462c00000057415645666d7420100000000100020080bb000000ee0200040010006461746108000000"));
        f.write(dados);
        f.flush();
        Wav w(f.fileName());
        QCOMPARE(w.hz,48000);
        QCOMPARE(w.canais,2);
        QCOMPARE(w.ler(0,960).pcm,l.pcm);
        QCOMPARE(w.posicao(),2);
        w.buscar(0);
        QCOMPARE(w.ler(1,960).pcm,r.pcm);
        QVERIFY(w.ler(1,10).pcm.isEmpty());
        QVERIFY(f.resize(47));
        QVERIFY_EXCEPTION_THROWN(Wav{f.fileName()},std::runtime_error);
    }
    void grade() {
        for(bool altas:{false,true}) for(int cc=1;cc<=4;cc++)
        for(int linhas=2;linhas<=4;linhas++) for(int base=linhas;base<=15;base++) {
            Cea c({{"cc",cc},{"linhas",linhas},{"base",base},{"largura",12},{"maiusculas",altas}});
            auto dados=c.iniciar();
            QMap<qsizetype,QStringList> previas;
            for(auto t:QStringList{"ação","é","céu","pão","limão","ótimo","água","você","à","câmara",
                                    "órgãos","saúde","avô","país","informações","responsabilidade"}) {
                dados+=c.publicar({t,0,0,1,t=="pão"});
                previas.insert(dados.size(),c.tela());
            }
            QStringList esperado{QString()};
            int rol=0,linha=0;
            auto basico=[](int x) {
                static const QMap<int,QChar> tabela{{42,u'á'},{92,u'é'},{94,u'í'},{95,u'ó'},{96,u'ú'},{123,u'ç'}};
                return tabela.value(x,QChar(x));
            };
            for(int i=0;i<dados.size();i+=2) {
                if(previas.contains(i)) QCOMPARE(esperado,previas.value(i));
                int a=quint8(dados[i]),b=quint8(dados[i+1]);
                QVERIFY(std::popcount(unsigned(a))%2 && std::popcount(unsigned(b))%2);
                a&=127;b&=127;
                if(a>=32) {
                    esperado.last()+=basico(a);
                    if(b) esperado.last()+=basico(b);
                    continue;
                }
                QCOMPARE(bool(a&8),cc%2==0);
                a&=~8;
                if(b>=64) {
                    int codigo=(a&7)*2+((b>>5)&1);
                    int tabela[]={11,0,1,2,3,4,12,13,14,15,5,6,7,8,9,10};
                    linha=tabela[codigo];
                } else if(a==20 && b>=37 && b<=39) rol=b-35;
                else if(a==20 && b==45) {
                    esperado<<QString();
                    if(esperado.size()>rol) esperado.removeFirst();
                } else if(a==17) {
                    static const QMap<int,QString> especiais{{0x38,"à"},{0x3b,"â"},{0x3c,"ê"},{0x3e,"ô"}};
                    QVERIFY(especiais.contains(b));
                    esperado.last()+=especiais.value(b);
                } else if(a==18 || a==19) {
                    static const QMap<int,QString> mapa{{0x1220,"Á"},{0x1221,"É"},{0x1222,"Ó"},
                        {0x1223,"Ú"},{0x1230,"À"},{0x1231,"Â"},{0x1232,"Ç"},{0x1234,"Ê"},
                        {0x123a,"Ô"},{0x1320,"Ã"},{0x1321,"ã"},{0x1322,"Í"},{0x1327,"Õ"},{0x1328,"õ"}};
                    QVERIFY(mapa.contains(a*256+b));
                    esperado.last().chop(1);
                    esperado.last()+=mapa.value(a*256+b);
                }
            }
            QCOMPARE(rol,linhas);
            QCOMPARE(linha,base);
            QCOMPARE(c.tela(),esperado);
            for(const auto& tela:previas) for(const auto& texto:tela) QVERIFY(texto.size()<=12);
        }
    }
    void servicos() {
        QTcpServer servidor;
        QVERIFY(servidor.listen(QHostAddress::LocalHost));
        QSet<QString> reservas;
        for(int cc=1;cc<=4;++cc) {
            QJsonObject op{{"cc",cc},{"enviar",true},{"host","127.0.0.1"},{"porta",int(servidor.serverPort())}};
            Cea cea(op);
            Evertz saida(reservas);
            QVERIFY(saida.abrir(op,cea.iniciar()));
            QTRY_VERIFY(servidor.hasPendingConnections());
            auto cliente=servidor.nextPendingConnection();
            auto cabecalho=QByteArray("\0013 4 C")+QByteArray::number(cc)+"\r";
            QTRY_COMPARE(cliente->bytesAvailable(),cabecalho.size()+6);
            QCOMPARE(cliente->readAll(),cabecalho+cea.iniciar());
            cliente->write(QByteArray::fromHex("ff"));
            cliente->flush();
            QTest::qWait(10);
            cliente->write(QByteArray::fromHex("fb01"));
            QTRY_COMPARE(cliente->bytesAvailable(),3);
            QCOMPARE(cliente->readAll(),QByteArray::fromHex("fffe01"));
            auto pares=cea.publicar({"AÇÃO"});
            pares+=cea.publicar({"OLÁ",0,0,2,true});
            saida.adicionar(pares);
            QElapsedTimer espera;
            espera.start();
            while(saida.pendentes() && espera.elapsed()<3000) {
                saida.atualizar();
                QTest::qWait(10);
            }
            QVERIFY(!saida.pendentes());
            pares.replace(QByteArray(1,char(255)),QByteArray(2,char(255)));
            QTRY_COMPARE(cliente->bytesAvailable(),pares.size());
            QCOMPARE(cliente->readAll(),pares);
            saida.desligar();
            QTRY_COMPARE(cliente->bytesAvailable(),1);
            QCOMPARE(cliente->readAll(),QByteArray(1,3));
            QVERIFY(reservas.isEmpty());
        }
    }
    void transporte() {
        QTcpServer receptor;
        QVERIFY(receptor.listen(QHostAddress::LocalHost));
        QSet<QString> destinos;
        QJsonObject op{{"host","127.0.0.1"},{"porta",int(receptor.serverPort())},{"idade",120}};
        Evertz previa(destinos),a(destinos),b(destinos),duplicado(destinos);
        QVERIFY(previa.abrir(op,{}));
        QVERIFY(destinos.isEmpty());
        QVERIFY(!receptor.hasPendingConnections());
        op["enviar"]=true;
        QVERIFY(a.abrir(op,"AB"));
        QVERIFY(!duplicado.abrir(op,"AB"));
        QTRY_VERIFY(receptor.hasPendingConnections());
        auto cliente=receptor.nextPendingConnection();
        QTRY_VERIFY(cliente->bytesAvailable()>=10);
        QCOMPARE(cliente->readAll(),QByteArray("\0013 4 C1\rAB"));
        cliente->write("\023");
        QTRY_VERIFY(a.estado().contains("espera"));
        a.adicionar("XY");
        a.atualizar();
        op["cc"]=2;
        QVERIFY(b.abrir(op,{}));
        QTRY_VERIFY(receptor.hasPendingConnections());
        auto segundo=receptor.nextPendingConnection();
        b.adicionar("OK");
        b.atualizar();
        QTRY_VERIFY(segundo->bytesAvailable()>=10);
        QCOMPARE(segundo->readAll(),QByteArray("\0013 4 C2\rOK"));
        QTest::qWait(150);
        a.atualizar();
        QCOMPARE(a.descartes,1);
        cliente->write("\021");
        QTRY_VERIFY(a.estado().contains("conectado"));
        a.adicionar("CD");
        a.atualizar();
        QTRY_COMPARE(cliente->bytesAvailable(),2);
        QCOMPARE(cliente->readAll(),"CD");
        cliente->abort();
        QTRY_VERIFY(a.estado().contains("indisponível"));
        QTest::qWait(1100);
        a.atualizar();
        QTRY_VERIFY(receptor.hasPendingConnections());
        QTRY_COMPARE(a.conexoes,2);
        QCOMPARE(b.conexoes,1);
    }
};
QTEST_GUILESS_MAIN(Regras)
#include "regras.moc"
