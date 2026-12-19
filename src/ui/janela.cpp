#include "janela.h"

namespace esc {
namespace {
QString dispositivoAtivo(const QJsonObject& dados,bool detalhar=false) {
    if(dados.isEmpty()) return "Sem dispositivo ativo";
    const auto indice=dados.value("gpu").toInt(-1);
    if(indice<0) return "CPU";
    const auto placa=dados.value("gpus").toArray().at(indice).toObject();
    if(placa.isEmpty()) return QString("GPU %1").arg(indice);
    auto nome=QString("GPU (%1)").arg(placa["backend"].toString());
    if(detalhar) nome+=QString(" · GPU %1 · %2").arg(indice).arg(placa["nome"].toString());
    return nome;
}
}

Janela::Janela(QString pasta,QString preferencias):servico(new Estacao(pasta)),caminho(preferencias) {
    setWindowTitle("Escutenus");
    setWindowIcon(icone("marca"));
    resize(1240,790);
    setMinimumSize(860,570);
    QFile estilo(":/themes/grafite.qss");
    if(estilo.open(QFile::ReadOnly)) qApp->setStyleSheet(QString::fromUtf8(estilo.readAll()));
    auto layout=new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    auto barra=new QFrame;
    barra->setObjectName("barra");
    auto topo=new QHBoxLayout(barra);
    topo->setContentsMargins(22,6,15,6);
    auto logo=new QLabel;
    logo->setPixmap(windowIcon().pixmap(31,31));
    topo->addWidget(logo);
    topo->addSpacing(6);
    topo->addWidget(rotulo("Escutenus","marca"));
    topo->addStretch();
    estado=rotulo("●  Preparando motor…");
    estado->setObjectName("motor");
    topo->addWidget(estado);
    topo->addSpacing(12);
    auto preferenciasMotor=new QToolButton;
    preferenciasMotor->setObjectName("ajustesMotor");
    preferenciasMotor->setIcon(icone("ajustes"));
    preferenciasMotor->setIconSize({21,21});
    preferenciasMotor->setToolTip("Configurações globais e diagnóstico");
    preferenciasMotor->setAccessibleName(preferenciasMotor->toolTip());
    topo->addWidget(preferenciasMotor);
    layout->addWidget(barra);
    auto corpo=new QHBoxLayout;
    corpo->setSpacing(0);
    auto lateral=new QFrame;
    lateral->setObjectName("lateral");
    lateral->setMinimumWidth(190);
    lateral->setMaximumWidth(270);
    auto coluna=new QVBoxLayout(lateral);
    coluna->setContentsMargins(12,12,12,14);
    auto cabecalho=new QHBoxLayout;
    cabecalho->addSpacing(9);
    cabecalho->addWidget(rotulo("Instâncias","secao"));
    cabecalho->addStretch();
    auto mais=botao("+");
    mais->setStyleSheet("font-size:24px;padding:2px 9px");
    mais->setAccessibleName("Adicionar instância");
    cabecalho->addWidget(mais);
    coluna->addLayout(cabecalho);
    lista=new QListWidget;
    lista->setObjectName("lista");
    lista->setSpacing(2);
    lista->setContextMenuPolicy(Qt::CustomContextMenu);
    coluna->addWidget(lista);
    auto editar=botao("•••    Gerenciar");
    coluna->addWidget(editar);
    corpo->addWidget(lateral,1);
    paineis=new QStackedWidget;
    corpo->addWidget(paineis,4);
    layout->addLayout(corpo,1);
    servico->moveToThread(&thread);
    connect(&thread,&QThread::finished,servico,&QObject::deleteLater);
    connect(this,&Janela::comando,servico,&Estacao::comando);
    connect(servico,&Estacao::evento,this,&Janela::receber);
    thread.start();
    connect(lista,&QListWidget::currentRowChanged,paineis,&QStackedWidget::setCurrentIndex);
    connect(mais,&QPushButton::clicked,this,[this]{
        auto nome=QInputDialog::getText(this,"Adicionar instância","Nome da programação").trimmed();
        if(!nome.isEmpty()) inserir(nova(nome));
    });
    connect(lista,&QListWidget::customContextMenuRequested,this,&Janela::menu);
    connect(editar,&QPushButton::clicked,this,[this]{menu(lista->visualItemRect(lista->currentItem()).center());});
    connect(preferenciasMotor,&QToolButton::clicked,this,&Janela::configurar);
    restaurar();
    emit comando({{"tipo","motor"},{"config",ajustes}});
    emit comando({{"tipo","fontes"}});
}
Janela::~Janela() {
    salvar();
    thread.quit();
    thread.wait();
}
Painel* Janela::painel(int i) const {return static_cast<Painel*>(paineis->widget(i));}
void Janela::inserir(QJsonObject op) {
    auto p=new Painel(op);
    auto item=new QListWidgetItem(p->nome(),lista);
    auto atualizar=[item](QString nome,QString situacao,QString cor) {
        if(item->text()==nome && item->toolTip()==situacao) return;
        item->setText(nome);
        item->setToolTip(situacao);
        item->setData(Qt::AccessibleTextRole,nome+" · "+situacao);
        QPixmap pix(18,18);
        pix.fill(Qt::transparent);
        QPainter pintor(&pix);
        pintor.setRenderHint(QPainter::Antialiasing);
        pintor.setPen(Qt::NoPen);
        pintor.setBrush(QColor(cor));
        if(situacao=="Pausada") {
            pintor.drawRoundedRect(3,3,4,12,1,1);
            pintor.drawRoundedRect(11,3,4,12,1,1);
        } else if(situacao=="Parada") pintor.drawRoundedRect(4,4,10,10,2,2);
        else if(situacao=="Ativa") pintor.drawEllipse(3,3,12,12);
        else pintor.drawPolygon(QPolygon{{9,1},{17,16},{1,16}});
        pintor.end();
        item->setIcon(QIcon(pix));
    };
    atualizar(p->nome(),"Parada","#87919e");
    connect(p,&Painel::estado,this,atualizar);
    connect(p,&Painel::comando,this,&Janela::comando);
    paineis->addWidget(p);
    lista->setCurrentItem(item);
    if(!motor.isEmpty()) p->receber(motor);
    if(!dispositivos.isEmpty()) p->receber(dispositivos);
    p->consultar();
}
void Janela::menu(QPoint pos) {
    auto item=lista->itemAt(pos);
    if(!item) return;
    int i=lista->row(item);
    auto p=painel(i);
    QMenu opcoes;
    auto renomear=opcoes.addAction("Renomear");
    auto duplicar=opcoes.addAction("Duplicar configurações");
    auto excluir=opcoes.addAction("Excluir");
    auto escolha=opcoes.exec(lista->viewport()->mapToGlobal(pos));
    if(escolha==renomear) {
        auto nome=QInputDialog::getText(this,"Renomear","Nome da programação",QLineEdit::Normal,p->nome()).trimmed();
        if(!nome.isEmpty()) p->renomear(nome);
    } else if(escolha==duplicar) inserir(nova(p->nome()+" · cópia",p->preferencias()));
    else if(escolha==excluir && QMessageBox::question(this,"Excluir instância",
            "Excluir "+p->nome()+" e encerrar a sessão?")==QMessageBox::Yes) {
        emit comando({{"tipo","parar"},{"id",p->id()}});
        paineis->removeWidget(p);
        delete p;
        delete lista->takeItem(i);
        if(!lista->count()) inserir(nova("Programação 1"));
        else paineis->setCurrentIndex(lista->currentRow());
    }
}
void Janela::restaurar() {
    QFile f(caminho);
    if(!caminho.isEmpty() && f.open(QFile::ReadOnly)) {
        auto prefs=QJsonDocument::fromJson(f.readAll()).object();
        ajustes=prefs["motor"].toObject();
        QSet<QString> ids;
        for(auto op:prefs["instancias"].toArray()) {
            auto dados=op.toObject();
            dados.remove("enviar");
            auto id=dados["id"].toString();
            if(id.isEmpty() || ids.contains(id)) continue;
            ids.insert(id);
            inserir(dados);
        }
        lista->setCurrentRow(qBound(0,prefs["selecao"].toInt(),qMax(0,lista->count()-1)));
    }
    if(!lista->count()) inserir(nova("Programação 1"));
}
void Janela::salvar() {
    if(caminho.isEmpty()) return;
    QJsonArray instancias;
    for(int i=0;i<paineis->count();++i) instancias.append(painel(i)->preferencias());
    QJsonObject prefs{{"motor",ajustes},{"selecao",lista->currentRow()},{"instancias",instancias}};
    QSaveFile f(caminho);
    auto dados=QJsonDocument(prefs).toJson();
    if(!f.open(QFile::WriteOnly) || f.write(dados)!=dados.size() || !f.commit())
        qWarning("Não foi possível salvar as configurações.");
}
void Janela::receber(QJsonObject r) {
    auto tipo=r["tipo"].toString();
    if(tipo=="gpu") {
        gpu=QString("Placa NVIDIA · uso total %1% · VRAM total em uso %2 MiB").arg(r["uso"].toInt()).arg(r["vram"].toInt());
        return;
    }
    if(tipo=="pronto") {
        gpu.clear();
        carregando=false;
        motor=r;
        const auto dados=motor["motor"].toObject();
        estado->setText("●  Motor pronto · "+dispositivoAtivo(dados));
        estado->setToolTip(dispositivoAtivo(dados,true));
        estado->setStyleSheet("color:#55edb3");
        emit disponibilidade(true);
    } else if(tipo=="offline" || tipo=="erro") {
        if(tipo=="erro") estado->setToolTip(r["motivo"].toString());
        else if(!motor.isEmpty()) estado->setToolTip({});
        motor={};
        carregando=false;
        estado->setText("●  Motor indisponível");
        estado->setStyleSheet("color:#ffb169");
        emit disponibilidade(false);
    } else if(tipo=="fontes") dispositivos=r;
    if(r.contains("ram")) {ram=r["ram"].toInteger();cpu=r["cpu"].toDouble();}
    for(int i=0;i<paineis->count();++i)
        if(!r.contains("id") || painel(i)->id()==r["id"]) painel(i)->receber(r);
}
void Janela::configurar() {
    QDialog dlg(this);
    dlg.setWindowTitle("Motor e diagnóstico");
    dlg.resize(680,610);
    auto l=new QVBoxLayout(&dlg);
    auto atual=rotulo({},"dispositivoAtivo");
    atual->setWordWrap(true);
    l->addWidget(atual);
    auto abas=new QTabWidget;
    auto editor=new Editor(true);
    editor->parametros();
    editor->definir(ajustes);
    abas->addTab(rolagem(editor),"Ajustes globais");
    auto diagnostico=new QPlainTextEdit;
    diagnostico->setReadOnly(true);
    abas->addTab(diagnostico,"Diagnóstico");
    l->addWidget(abas);
    QStringList ativas;
    for(int i=0;i<paineis->count();++i) if(painel(i)->ativo()) ativas<<painel(i)->nome();
    auto aviso=rotulo(ativas.isEmpty()?"Ao aplicar, o motor será recarregado.":
            "Ao aplicar, estas instâncias reiniciarão em prévia — "+ativas.join(", "),"aviso");
    aviso->setWordWrap(true);
    l->addWidget(aviso);
    auto botoes=new QDialogButtonBox;
    botoes->addButton("Cancelar",QDialogButtonBox::RejectRole);
    auto aplicar=botoes->addButton("Aplicar e recarregar",QDialogButtonBox::AcceptRole);
    l->addWidget(botoes);
    connect(botoes,&QDialogButtonBox::accepted,&dlg,&QDialog::accept);
    connect(botoes,&QDialogButtonBox::rejected,&dlg,&QDialog::reject);
    auto atualizarSeletor=[&]{
        const auto dados=motor.value("motor").toObject();
        const auto placas=dados["gpus"].toArray();
        atual->setText(dados.isEmpty() ? estado->text() : "Em uso · "+dispositivoAtivo(dados,placas.size()>1));
        atual->setToolTip(estado->toolTip());
        editor->atualizarDispositivos(placas,dados["gpu"].toInt(-1));
        aplicar->setEnabled(!carregando);
    };
    connect(this,&Janela::disponibilidade,&dlg,atualizarSeletor);
    atualizarSeletor();
    QTimer amostra;
    auto atualizar=[&]{
        const auto dados=motor.value("motor").toObject();
        QString destino=dispositivoAtivo(dados,true);
        QString s=QString("NeMo-Speech.cpp 0.3.1 · %1 · %2 MiB RSS · %3 ativas\n")
                  .arg(destino).arg(ram/1048576).arg(ativas.size());
        s+=QString("CPU do motor %1% (100% por núcleo)\n").arg(cpu,0,'f',1);
        if(dados["gpu"].toInt(-1)>=0) s+=(gpu.isEmpty()?QString("Medição de GPU indisponível"):gpu)+"\n";
        for(auto v:dados["modelos"].toObject()) s+=v.toObject().value("id").toString()+" · Q8_0\n";
        for(int i=0;i<paineis->count();++i) s+="\n"+painel(i)->diagnostico()+"\n";
        diagnostico->setPlainText(s);
    };
    connect(&amostra,&QTimer::timeout,&dlg,atualizar);
    amostra.start(1000);
    atualizar();
    if(dlg.exec()==QDialog::Accepted) {
        ajustes=editor->valores();
        salvar();
        motor={};
        carregando=true;
        estado->setToolTip({});
        estado->setText("●  Recarregando motor…");
        emit comando({{"tipo","motor"},{"config",ajustes}});
    }
}
}
