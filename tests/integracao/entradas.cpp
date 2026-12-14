#include "ui/painel.h"
#include <QtTest>
using namespace esc;

class Entradas:public QObject {
    Q_OBJECT
private slots:
    void selecao() {
        QJsonObject mic{{"id","mic"},{"nome","Analógica"},{"canais",1}};
        QJsonObject monitor{{"id","monitor"},{"nome","Monitor da saída — HDMI"},{"canais",2}};
        QJsonObject outro{{"id","outro"},{"nome","Monitor da saída — Analógica"},{"canais",2}};
        auto config=nova("Canal de teste");
        config["dispositivo"]="monitor";
        config["canal"]=1;
        config["fonte"]="Nome antigo";
        Painel p(config);
        p.resize(870,600);
        p.show();
        p.findChild<QTabWidget*>()->setCurrentIndex(1);
        auto arvore=p.findChild<QTreeWidget*>();
        auto sistema=[&]{return arvore->topLevelItem(1);};
        auto publicar=[&](QJsonArray dispositivos){
            p.receber({{"tipo","fontes"},{"lista",dispositivos}});
        };
        QSignalSpy comandos(&p,&Painel::comando);
        publicar({outro,mic,monitor});
        QCOMPARE(sistema()->childCount(),3);
        QCOMPARE(arvore->currentItem(),sistema()->child(2));
        QCOMPARE(p.preferencias()["fonte"].toString(),monitor["nome"].toString());
        QCheckBox* todos=nullptr;
        for(auto caixa:p.findChildren<QCheckBox*>())
            if(caixa->text()=="Mostrar todos os canais") todos=caixa;
        QVERIFY(todos);
        todos->setChecked(true);
        QCOMPARE(sistema()->child(1)->childCount(),0);
        QCOMPARE(sistema()->child(2)->childCount(),2);
        QCOMPARE(arvore->currentItem(),sistema()->child(2)->child(1));
        QVERIFY(sistema()->child(2)->isExpanded());
        sistema()->child(0)->setExpanded(true);
        publicar({monitor,outro,mic});
        QCOMPARE(arvore->currentItem(),sistema()->child(0)->child(1));
        QVERIFY(sistema()->child(1)->isExpanded());
        publicar({outro,mic});
        QCOMPARE(p.preferencias()["dispositivo"].toString(),"monitor");
        QCOMPARE(p.preferencias()["canal"].toInt(),1);
        bool aviso=false;
        for(auto rotulo:p.findChildren<QLabel*>())
            if(rotulo->text().contains("HDMI") && rotulo->text().contains("indisponível")) aviso=true;
        QVERIFY(aviso);
        publicar({mic,monitor,outro});
        QCOMPARE(arvore->currentItem(),sistema()->child(1)->child(1));
        arvore->itemActivated(sistema()->child(2)->child(0),0);
        QCOMPARE(p.preferencias()["dispositivo"].toString(),"outro");
        QCOMPARE(p.preferencias()["canal"].toInt(),0);
        QCOMPARE(comandos.size(),0);
    }
};
QTEST_MAIN(Entradas)
#include "entradas.moc"
