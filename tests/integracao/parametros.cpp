#include "ui/componentes.h"
#include <QtTest>

using namespace esc;
class Parametros: public QObject {
    Q_OBJECT
private slots:
    void painel() {
        Editor e(true);
        e.parametros();
        auto padroes=e.valores();
        for(const auto& p:globais) {
            auto campo=e.findChild<QWidget*>(chave(p));
            QVERIFY(campo);
            QVERIFY(campo->toolTip().contains(p.chave));
            QCOMPARE(padroes.value(chave(p)).toDouble(),p.padrao);
        }
        auto alterados=padroes;
        alterados["enabled"]=true;
        alterados["enable"]=false;
        alterados["preset"]="v3-streaming";
        alterados["rnnt_right_context"]=6;
        alterados["threads"]=2;
        e.definir(alterados);
        QCOMPARE(e.valores(),alterados);
        QVERIFY(!e.findChild<QWidget*>("chunk")->isEnabled());
        QVERIFY(e.findChild<QWidget*>("max_batch_size")->isEnabled());
        e.restaurar();
        QCOMPARE(e.valores(),padroes);
        Editor local;
        local.parametros();
        auto valores=local.valores();
        valores["language_code"]="pt-PT";
        valores["phrases"]="Escutenus";
        valores["stop_history_eou_ms"]=500;
        valores["boost"]=3.5;
        local.definir(valores);
        QCOMPARE(local.valores(),valores);
        local.restaurar();
        QCOMPARE(local.valores()["language_code"].toString(),"pt-BR");
    }
};
QTEST_MAIN(Parametros)
#include "parametros.moc"
