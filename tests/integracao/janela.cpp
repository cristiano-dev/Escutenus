#include "ui/janela.h"
#include <QtTest>

using namespace esc;
class JanelaTeste:public QObject {
    Q_OBJECT
private slots:
    void dispositivo() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const auto arquivo=dir.filePath("estado.json");
        const auto resultado=qEnvironmentVariable("ESC_RESULTADO");
        QDir().mkpath(resultado);
        const auto gpu="GPU ("+qEnvironmentVariable("ESC_TESTE_GPU")+")";
        Janela janela(qEnvironmentVariable("ESC_MODELOS"),arquivo);
        janela.show();
        auto estado=janela.findChild<QLabel*>("motor");
        auto ajustes=janela.findChild<QToolButton*>("ajustesMotor");
        QVERIFY(estado && ajustes);
        QTRY_VERIFY_WITH_TIMEOUT(estado->text().contains("Motor pronto · CPU"),30000);

        int indice=-1;
        auto trocar=[&](QString atual,QString alvo,QString imagem) {
            QTimer::singleShot(0,&janela,[&,atual,alvo,imagem]{
                auto dlg=janela.findChild<QDialog*>();
                QVERIFY(dlg);
                // Fecha o diálogo mesmo se alguma verificação falhar antes de aplicar.
                QTimer::singleShot(0,dlg,&QDialog::reject);
                auto ativo=dlg->findChild<QLabel*>("dispositivoAtivo");
                QVERIFY(ativo && ativo->text().contains("Em uso · "+atual));
                auto botoes=dlg->findChildren<QPushButton*>("dispositivo");
                QPushButton* proximo=nullptr;
                for(auto b:botoes) {
                    QCOMPARE(b->isChecked(),b->text()==atual);
                    if(b->text()==alvo) proximo=b;
                }
                QVERIFY(proximo && proximo->isEnabled());
                QVERIFY(dlg->grab().save(resultado+"/"+imagem+".png"));
                proximo->click();
                QVERIFY(proximo->isChecked());
                if(alvo==gpu) {
                    auto seletor=dlg->findChild<QWidget*>("gpu");
                    QVERIFY(seletor);
                    auto placas=seletor->findChild<QComboBox*>();
                    QVERIFY(placas && placas->currentData().isValid());
                    indice=placas->currentData().toInt();
                }
                QVERIFY(ativo->text().contains("Em uso · "+atual));
                QVERIFY(estado->text().contains(atual));
                auto caixa=dlg->findChild<QDialogButtonBox*>();
                QVERIFY(caixa);
                for(auto b:caixa->buttons())
                    if(caixa->buttonRole(b)==QDialogButtonBox::AcceptRole) b->click();
            });
            ajustes->click();
        };
        trocar("CPU",gpu,"seletor-cpu");
        QVERIFY(!estado->text().contains("CPU"));
        QTRY_VERIFY_WITH_TIMEOUT(estado->text().contains("Motor pronto · "+gpu),30000);
        QVERIFY(estado->toolTip().contains(QString("GPU %1").arg(indice)));
        QFile preferencias(arquivo);
        QVERIFY(preferencias.open(QFile::ReadOnly));
        QCOMPARE(QJsonDocument::fromJson(preferencias.readAll()).object()["motor"].toObject()["gpu"].toInt(-1),indice);
        preferencias.close();
        trocar(gpu,"CPU","seletor-gpu");
        QTRY_VERIFY_WITH_TIMEOUT(estado->text().contains("Motor pronto · CPU"),30000);
    }

    void operacao() {
        qputenv("ESC_SEM_AUDIO_FISICO","1");
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto pasta=QDir(qEnvironmentVariable("ESC_FONTES"));
        QString arquivo=dir.filePath("estado.json");
        QJsonObject primeiro=nova("Jornal Local");
        primeiro["arquivo"]=pasta.absoluteFilePath("A.wav");
        primeiro["fonte"]="A.wav";
        primeiro["canal"]=0;
        primeiro["ia"]=QJsonObject{{"language_code","en-US"}};
        primeiro["enviar"]=true;
        auto segundo=nova("Estúdio B",primeiro);
        segundo["arquivo"]=pasta.absoluteFilePath("B.wav");
        segundo["fonte"]="B.wav";
        segundo["rapido"]=true;
        auto terceiro=nova("Entrevista",primeiro);
        terceiro["arquivo"]=dir.filePath("ausente.wav");
        terceiro["fonte"]="ausente.wav";
        QFile f(arquivo);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QJsonDocument(QJsonObject{{"instancias",QJsonArray{primeiro,segundo,terceiro}}}).toJson());
        f.close();
        QString resultado=qEnvironmentVariable("ESC_RESULTADO");
        {
            Janela janela(qEnvironmentVariable("ESC_MODELOS"),arquivo);
            janela.show();
            auto lista=janela.findChild<QListWidget*>("lista");
            auto conjunto=janela.findChild<QStackedWidget*>();
            auto a=static_cast<Painel*>(conjunto->widget(0));
            auto b=static_cast<Painel*>(conjunto->widget(1));
            auto c=static_cast<Painel*>(conjunto->widget(2));
            QFile logA(resultado+"/janela-A.jsonl"),logB(resultado+"/janela-B.jsonl");
            if(!resultado.isEmpty()) {
                QVERIFY(logA.open(QIODevice::WriteOnly) && logB.open(QIODevice::WriteOnly));
                for(auto par:{qMakePair(a,&logA),qMakePair(b,&logB)}) {
                    auto destino=par.second;
                    connect(par.first,&Painel::publicado,destino,[destino](QJsonObject e){
                        destino->write(QJsonDocument(e).toJson(QJsonDocument::Compact)+'\n');
                    });
                }
            }
            QCOMPARE(lista->count(),3);
            QVERIFY(!a->preferencias().contains("enviar"));
            auto acao=[](Painel* p,QString nome) -> QPushButton* {
                for(auto btn:p->findChildren<QPushButton*>()) if(btn->text()==nome) return btn;
                return nullptr;
            };
            auto motor=janela.findChild<QLabel*>("motor");
            QTRY_VERIFY_WITH_TIMEOUT(motor->text().contains("pronto"),30000);
            QVERIFY(motor->text().contains("CPU"));
            QTRY_VERIFY(lista->item(2)->toolTip().contains("WAV inválido"));
            QCOMPARE(lista->currentRow(),0);
            QVERIFY(!c->ativo() && c->id()!=a->id());
            QCOMPARE(c->findChild<QListWidget*>()->count(),0);
            QVERIFY(acao(a,"Iniciar")->isEnabled());
            auto abas=a->findChild<QTabWidget*>();
            QCOMPARE(abas->count(),5);
            for(int i=0;i<5;++i) {
                abas->setCurrentIndex(i);
                QTest::qWait(60);
                if(!resultado.isEmpty()) janela.grab().save(resultado+"/aba"+QString::number(i)+".png");
            }
            abas->setCurrentIndex(0);
            QElapsedTimer relogio;
            relogio.start();
            QTimer pulso;
            qint64 ultimo=0,maior=0;
            connect(&pulso,&QTimer::timeout,&janela,[&]{
                auto agora=relogio.elapsed();
                maior=qMax(maior,agora-ultimo);
                ultimo=agora;
            });
            pulso.start(20);
            acao(a,"Iniciar")->click();
            lista->setCurrentRow(1);
            acao(b,"Iniciar")->click();
            QTRY_VERIFY_WITH_TIMEOUT(acao(b,"Pausar") && acao(b,"Pausar")->isEnabled(),5000);
            acao(b,"Pausar")->click();
            QTRY_VERIFY(acao(b,"Retomar"));
            lista->setCurrentRow(0);
            QVERIFY(!c->ativo());
            QTRY_VERIFY(acao(a,"Pausar") && acao(a,"Pausar")->isEnabled());
            acao(a,"Pausar")->click();
            QTRY_VERIFY(acao(a,"Retomar"));
            acao(b,"Retomar")->click();
            acao(a,"Retomar")->click();
            QTRY_VERIFY_WITH_TIMEOUT(a->findChild<QListWidget*>()->count()>0,40000);
            QVERIFY(a->ativo());
            QTest::qWait(2600);
            if(!resultado.isEmpty()) janela.grab().save(resultado+"/ativa.png");
            acao(a,"Parar")->click();
            QVERIFY(!a->ativo());
            lista->setCurrentRow(1);
            Onda* onda=nullptr;
            for(auto campo:b->findChildren<QWidget*>())
                if(auto o=dynamic_cast<Onda*>(campo)) onda=o;
            QVERIFY(onda);
            QTRY_VERIFY_WITH_TIMEOUT(onda->progresso>6000,60000);
            QVERIFY(b->ativo());
            const auto analisado=onda->progresso;
            QTest::keyClick(onda,Qt::Key_Left);
            QCOMPARE(onda->cursor,analisado-5000);
            const auto consulta=onda->cursor;
            QTRY_VERIFY_WITH_TIMEOUT(onda->progresso>analisado,30000);
            QCOMPARE(onda->cursor,consulta);
            QTRY_VERIFY_WITH_TIMEOUT(!b->ativo(),90000);
            QVERIFY(b->findChild<QListWidget*>()->count()>=2);
            qInfo().noquote()<<"Maior intervalo da UI em ms"<<maior<<"Tempo em ms"<<relogio.elapsed();
            qInfo().noquote()<<a->diagnostico()<<b->diagnostico();
            QVERIFY(maior<1000);
            janela.resize(900,600);
            QTest::qWait(100);
            if(!resultado.isEmpty()) janela.grab().save(resultado+"/compacta.png");
        }
        QVERIFY(f.open(QIODevice::ReadOnly));
        auto prefs=QJsonDocument::fromJson(f.readAll()).object()["instancias"].toArray();
        QCOMPARE(prefs.size(),3);
        QCOMPARE(prefs.at(0).toObject()["id"].toString(),primeiro["id"].toString());
        for(auto v:prefs) QVERIFY(!v.toObject().contains("enviar"));
        f.close();
        Janela restaurada(qEnvironmentVariable("ESC_MODELOS"),arquivo);
        restaurada.show();
        auto lista=restaurada.findChild<QListWidget*>("lista");
        QTRY_VERIFY_WITH_TIMEOUT(restaurada.findChild<QLabel*>("motor")->text().contains("pronto"),30000);
        QCOMPARE(lista->currentRow(),1);
        auto conjunto=restaurada.findChild<QStackedWidget*>();
        for(int i=0;i<3;++i) {
            auto p=static_cast<Painel*>(conjunto->widget(i));
            auto gravado=prefs.at(i).toObject();
            QCOMPARE(p->id(),gravado["id"].toString());
            QCOMPARE(p->preferencias()["ia"].toObject(),gravado["ia"].toObject());
            QCOMPARE(p->preferencias()["rapido"].toBool(),i==1);
            QVERIFY(!p->ativo() && !p->preferencias().contains("enviar"));
            QCOMPARE(p->findChild<QListWidget*>()->count(),0);
        }
    }
};
QTEST_MAIN(JanelaTeste)
#include "janela.moc"
