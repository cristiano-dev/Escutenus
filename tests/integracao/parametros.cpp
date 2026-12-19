#include "ui/componentes.h"
#include <QtTest>

using namespace esc;
class Parametros: public QObject {
    Q_OBJECT
private slots:
    void dispositivos() {
        Editor e(true);
        e.parametros();
        auto seletor=e.findChild<QWidget*>("gpu");
        QVERIFY(seletor);
        auto botoes=seletor->findChildren<QPushButton*>("dispositivo");
        QCOMPARE(botoes.size(),3);
        auto cpu=botoes[0],cuda=botoes[1],vulkan=botoes[2];
        QCOMPARE(cpu->text(),"CPU");
        QCOMPARE(cuda->text(),"GPU (CUDA)");
        QCOMPARE(vulkan->text(),"GPU (Vulkan)");
        QVERIFY(cpu->isChecked() && !cuda->isEnabled() && !vulkan->isEnabled());
        QCOMPARE(e.valores()["gpu"].toInt(),-1);

        const QJsonObject a{{"backend","Vulkan"},{"nome","Placa A"}};
        const QJsonObject b{{"backend","CUDA"},{"nome","Placa B"}};
        const QJsonObject c{{"backend","Vulkan"},{"nome","Placa C"}};
        e.atualizarDispositivos({a,b,c},1);
        QVERIFY(cuda->isChecked() && vulkan->isEnabled());
        QCOMPARE(e.valores()["gpu"].toInt(),1);
        auto placas=seletor->findChild<QComboBox*>();
        QVERIFY(placas && placas->isHidden());
        QTest::keyClick(vulkan,Qt::Key_Space);
        QCOMPARE(e.valores()["gpu"].toInt(),0);
        QVERIFY(!placas->isHidden());
        QCOMPARE(placas->count(),2);
        placas->setCurrentIndex(1);
        QVERIFY(placas->currentText().contains("Placa C"));
        const auto salvo=e.valores();
        QCOMPARE(salvo["gpu"].toInt(),2);
        e.restaurar();
        QVERIFY(cpu->isChecked() && placas->isHidden());
        QCOMPARE(e.valores()["gpu"].toInt(),-1);
        e.definir(salvo);
        QVERIFY(vulkan->isChecked());
        QCOMPARE(placas->currentIndex(),1);
        cuda->click();
        QCOMPARE(e.valores()["gpu"].toInt(),1);
        e.atualizarDispositivos({a},0);
        QVERIFY(vulkan->isChecked() && !cuda->isEnabled());
        QVERIFY(placas->isHidden());
        auto busca=e.findChild<QLineEdit*>();
        QVERIFY(busca);
        busca->setText("threads");
        QVERIFY(seletor->isHidden());
        busca->setText("CUDA");
        QVERIFY(!seletor->isHidden());
        QCOMPARE(e.valores()["gpu"].toInt(),0);
        cpu->click();
        QCOMPARE(e.valores()["gpu"].toInt(),-1);
    }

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
        QCOMPARE(local.valores()["language_code"].toString(),"auto");
        local.definir({{"language_code","pt-BR"}});
        local.idiomas({"auto","pt-BR","pt-PT","en-US"});
        QCOMPARE(local.valores()["language_code"].toString(),"pt-BR");
        auto valores=local.valores();
        valores["language_code"]="pt-PT";
        valores["phrases"]="Escutenus";
        valores["stop_history_eou_ms"]=500;
        valores["boost"]=3.5;
        local.definir(valores);
        QCOMPARE(local.valores(),valores);
        local.restaurar();
        QCOMPARE(local.valores()["language_code"].toString(),"auto");
    }
};
QTEST_MAIN(Parametros)
#include "parametros.moc"
