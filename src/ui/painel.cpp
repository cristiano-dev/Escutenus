#include "painel.h"
#include "manifesto.h"
#include <QHostAddress>

namespace esc {
Painel::Painel(QJsonObject op):origem(op) {
    auto l=new QVBoxLayout(this);
    l->setContentsMargins(22,16,22,12);
    auto topo=new QHBoxLayout;
    titulo=rotulo(op["nome"].toString(),"titulo");
    titulo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    topo->addWidget(titulo,1);
    modo=rotulo("Somente prévia","detalhe");
    topo->addWidget(modo);
    topo->addSpacing(12);
    acao=botao("Iniciar","principal");
    parar=botao("Parar","");
    reiniciar=botao("Reiniciar","");
    for(auto b:{acao,reiniciar,parar}) topo->addWidget(b);
    l->addLayout(topo);
    aviso=rotulo({},"aviso");
    aviso->setWordWrap(true);
    l->addWidget(aviso);
    abas=new QTabWidget;
    abas->setDocumentMode(true);
    abas->tabBar()->setDrawBase(false);
    l->addWidget(abas);
    operacao();
    entrada();
    ajustes();
    velocidade->setCurrentIndex(op["rapido"].toBool()?1:0);
    ia->definir(op["ia"].toObject());
    legenda->definir(op);
    saida->definir(op);
    connect(acao,&QPushButton::clicked,this,[this]{
        if(ligado) emit comando({{"tipo","pausa"},{"id",id()}});
        else if(origem["arquivo"].toString().isEmpty() && origem["dispositivo"].toString().isEmpty())
            abas->setCurrentIndex(1);
        else iniciar(onda->cursor>=onda->duracao || velocidade->currentIndex()?0:onda->cursor);
    });
    connect(parar,&QPushButton::clicked,this,&Painel::terminar);
    connect(reiniciar,&QPushButton::clicked,this,[this]{iniciar(0);});
    connect(velocidade,&QComboBox::currentIndexChanged,this,[this]{
        if(velocidade->currentIndex()) {
            auto op=saida->valores();
            op["enviar"]=false;
            saida->definir(op);
        }
        atualizar();
    });
    fontes();
    atualizar();
}
void Painel::operacao() {
    auto w=new QWidget;
    auto l=new QVBoxLayout(w);
    l->setContentsMargins(0,14,0,0);
    grade=new Grade;
    l->addWidget(grade,4);
    auto status=new QHBoxLayout;
    voz=rotulo("Voz não identificada");
    latencia=rotulo("Atraso  —");
    status->addWidget(voz);
    status->addStretch();
    status->addWidget(latencia);
    l->addLayout(status);
    linha=new QWidget;
    auto trilha=new QVBoxLayout(linha);
    trilha->setContentsMargins(0,10,0,0);
    auto controle=new QHBoxLayout;
    arquivo=rotulo({},"secao");
    arquivo->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    controle->addWidget(arquivo,1);
    onda=new Onda;
    onda->ir=[this](qint64 ms){navegar(ms);};
    auto menos=botao("−");
    auto mais=botao("+");
    menos->setAccessibleName("Reduzir zoom");
    mais->setAccessibleName("Ampliar zoom");
    controle->addWidget(menos);
    controle->addWidget(mais);
    connect(menos,&QPushButton::clicked,this,[this]{onda->zoom=qMax(1,onda->zoom/2);onda->update();});
    connect(mais,&QPushButton::clicked,this,[this]{onda->zoom=qMin(32,onda->zoom*2);onda->update();});
    velocidade=new QComboBox;
    velocidade->addItems({"Tempo real","Processamento rápido"});
    controle->addWidget(velocidade);
    trilha->addLayout(controle);
    trilha->addWidget(onda);
    l->addWidget(linha,1);
    auto abrir=botao("›   Histórico");
    l->addWidget(abrir,0,Qt::AlignLeft);
    historico=new QListWidget;
    historico->setWordWrap(true);
    historico->setMaximumHeight(185);
    historico->hide();
    l->addWidget(historico);
    connect(abrir,&QPushButton::clicked,this,[this,abrir]{
        historico->setVisible(historico->isHidden());
        abrir->setText(historico->isHidden()?"›   Histórico":"⌄   Histórico");
        historico->scrollToBottom();
    });
    connect(historico,&QListWidget::itemClicked,this,[this](auto item){
        if(!origem["arquivo"].toString().isEmpty()) navegar(item->data(Qt::UserRole).toLongLong());
    });
    abas->addTab(w,"Operação");
}
void Painel::entrada() {
    auto w=new QWidget;
    auto l=new QVBoxLayout(w);
    l->setContentsMargins(0,14,0,0);
    auto linha=new QHBoxLayout;
    canais=new QCheckBox("Mostrar todos os canais");
    auto atualizar=botao("Atualizar dispositivos","");
    auto abrir=botao("Abrir WAV…","principal");
    linha->addWidget(canais);
    linha->addStretch();
    linha->addWidget(atualizar);
    linha->addWidget(abrir);
    l->addLayout(linha);
    arvore=new QTreeWidget;
    arvore->setHeaderHidden(true);
    arvore->setAccessibleName("Fontes de áudio");
    l->addWidget(arvore);
    fonte=rotulo({},"detalhe");
    fonte->setWordWrap(true);
    l->addWidget(fonte);
    nivel=new QProgressBar;
    nivel->setTextVisible(false);
    nivel->setFixedHeight(9);
    nivel->setAccessibleName("Nível de entrada");
    nivel->setValue(0);
    l->addWidget(nivel);
    connect(canais,&QCheckBox::toggled,this,&Painel::fontes);
    connect(atualizar,&QPushButton::clicked,this,[this]{emit comando({{"tipo","fontes"}});});
    connect(abrir,&QPushButton::clicked,this,[this]{
        QString f=QFileDialog::getOpenFileName(this,"Selecionar áudio",{},"Áudio WAV (*.wav *.WAV)");
        if(!f.isEmpty()) selecionar({},QFileInfo(f).fileName(),0,f);
    });
    auto escolher=[this](QTreeWidgetItem* item){
        if(!item || item->data(0,Qt::UserRole).isNull()) return;
        auto dados=item->data(0,Qt::UserRole).toJsonObject();
        selecionar(dados["id"].toString(),dados["nome"].toString(),dados["canal"].toInt(),dados["arquivo"].toString());
    };
    connect(arvore,&QTreeWidget::itemClicked,this,escolher);
    connect(arvore,&QTreeWidget::itemActivated,this,escolher);
    abas->addTab(w,"Entrada");
}
void Painel::fontes() {
    QSet<QString> expandidos;
    for(QTreeWidgetItemIterator it(arvore,QTreeWidgetItemIterator::All);*it;++it)
        if((*it)->isExpanded()) expandidos.insert((*it)->data(0,Qt::UserRole+1).toString());
    arvore->clear();
    auto sdi=new QTreeWidgetItem(arvore,QStringList{"Áudio SDI"});
#ifndef ESC_DECKLINK
    auto aviso=new QTreeWidgetItem(sdi,QStringList{"DeckLink indisponível nesta compilação"});
    aviso->setDisabled(true);
#endif
    auto sistema=new QTreeWidgetItem(arvore,QStringList{"Áudio do sistema"});
    auto wav=new QTreeWidgetItem(arvore,QStringList{"Arquivo WAV"});
    const auto escolhido=origem.value("dispositivo").toString();
    const int canal=origem.value("canal").toInt();
    const auto f=origem.value("arquivo").toString();
    QTreeWidgetItem* selecionado=nullptr;
    auto adicionar=[&](QTreeWidgetItem* raiz,QJsonObject dados){
        int total=dados["canais"].toInt(1);
        auto nome=dados["nome"].toString();
        const auto id=dados.value("id").toString();
        const auto chave=id.isEmpty()?dados.value("arquivo").toString():id;
        const bool atual=(id.isEmpty()?chave==f:id==escolhido) && canal>=0 && canal<total;
        auto item=new QTreeWidgetItem(raiz,{nome+(total==1?"  ·  1 canal":QString("  ·  %1 canais").arg(total))});
        item->setData(0,Qt::UserRole+1,chave);
        if(atual && !id.isEmpty()) origem["fonte"]=nome;
        if(!canais->isChecked() || total==1) {
            item->setData(0,Qt::UserRole,dados);
            if(atual) selecionado=item;
            return;
        }
        for(int i=0;i<total;++i) {
            dados["canal"]=i;
            auto filho=new QTreeWidgetItem(item,QStringList{QString("Canal %1").arg(i+1)});
            filho->setData(0,Qt::UserRole,dados);
            if(atual && i==canal) selecionado=filho;
        }
        item->setExpanded(atual || expandidos.contains(chave));
    };
    for(auto v:dispositivos) {
        auto dados=v.toObject();
        adicionar(dados["id"].toString().startsWith("sdi:")?sdi:sistema,dados);
    }
    if(sdi->childCount()==0) {
        auto avisoSdi=new QTreeWidgetItem(sdi,QStringList{"Nenhuma entrada SDI encontrada. Confira o Desktop Video."});
        avisoSdi->setDisabled(true);
    }
    sdi->setExpanded(!sdi->child(0)->isDisabled());
    if(!f.isEmpty()) adicionar(wav,{{"arquivo",f},{"nome",QFileInfo(f).fileName()},{"canais",nCanais}});
    if(selecionado) {
        arvore->setCurrentItem(selecionado);
        if(escolhido.startsWith("sdi:")) sdi->setExpanded(true);
    }
    sistema->setExpanded(true);
    wav->setExpanded(true);
    arquivo->setText(QFileInfo(f).fileName());
    arquivo->setToolTip(f);
    auto nome=origem["fonte"].toString();
    auto resumo=nome.isEmpty()?QString("Escolha um dispositivo ou abra um WAV."):
        QString("%1   ·   Canal %2").arg(nome).arg(canal+1);
    if(!escolhido.isEmpty() && !selecionado) resumo+="   ·   Fonte indisponível";
    fonte->setText(resumo);
}
void Painel::selecionar(QString dispositivo,QString nome,int canal,QString caminho) {
    if(ligado) return;
    origem["dispositivo"]=dispositivo;
    origem["fonte"]=nome;
    origem["arquivo"]=caminho;
    origem["canal"]=canal;
    if(!dispositivo.isEmpty()) velocidade->setCurrentIndex(0);
    erro.clear();
    onda->cursor=onda->progresso=onda->duracao=0;
    onda->picos={};
    historico->clear();
    grade->linhas.clear();
    grade->update();
    consultar();
    QTimer::singleShot(0,this,&Painel::fontes);
    atualizar();
}
void Painel::consultar() {
    if(!origem["arquivo"].toString().isEmpty())
        emit comando({{"tipo","arquivo"},{"arquivo",origem["arquivo"]},{"id",id()},{"canal",origem["canal"]}});
}
void Painel::ajustes() {
    auto w=new QWidget;
    auto l=new QVBoxLayout(w);
    ia=new Editor;
    ia->parametros();
    l->addWidget(ia);
    modelos=rotulo({},"detalhe");
    modelos->setWordWrap(true);
    auto m=QJsonDocument::fromJson(manifesto).object().value("models").toObject();
    modelos->setText("NeMo-Speech.cpp 0.3.1 · GGUF Q8_0\n"+m.value("asr")["id"].toString()+
                     "\n"+m.value("speakers")["id"].toString());
    l->addWidget(modelos);
    l->addStretch();
    abas->addTab(rolagem(w),"IA");
    legenda=new Editor;
    auto linhas=legenda->inteiro("linhas","Linhas de rolagem",2,4,2);
    legenda->inteiro("largura","Largura",8,32,32,"colunas");
    auto base=legenda->inteiro("base","Linha-base",2,15,15);
    connect(linhas,&QSpinBox::valueChanged,base,&QSpinBox::setMinimum);
    legenda->opcao("maiusculas","Converter para maiúsculas",true);
    legenda->inteiro("ritmo","Limite de transmissão",1,29,25,"pares/s");
    legenda->inteiro("idade","Idade máxima",100,60000,5000,"ms");
    abas->addTab(rolagem(legenda),"Legendas");
    auto destino=new QWidget;
    auto painel=new QVBoxLayout(destino);
    saida=new Editor;
    saida->linha("host","Endereço IP")->setPlaceholderText("IP do HD9084");
    saida->inteiro("porta","Porta TCP",1,65535,23);
    saida->inteiro("cc","Serviço CC",1,4,1);
    saida->opcao("reconectar","Reconectar automaticamente",true);
    auto habilitar=saida->opcao("enviar","Enviar ao Evertz ao iniciar",false);
    connect(habilitar,&QCheckBox::toggled,this,[this,habilitar](bool marcado){
        if(marcado && velocidade->currentIndex()) {
            habilitar->setChecked(false);
            erro="O processamento rápido permite apenas prévia local.";
        }
        atualizar();
    });
    painel->addWidget(saida);
    conexao=rotulo("Somente prévia","detalhe");
    conexao->setWordWrap(true);
    painel->addWidget(conexao);
    auto local=botao("Voltar à prévia","");
    connect(local,&QPushButton::clicked,this,[this,habilitar]{
        habilitar->setChecked(false);
        emit comando({{"tipo","previa"},{"id",id()}});
    });
    painel->addWidget(local,0,Qt::AlignLeft);
    painel->addStretch();
    abas->addTab(rolagem(destino),"Saída");
}
void Painel::renomear(QString nome) {titulo->setText(nome);atualizar();}
QJsonObject Painel::preferencias() const {
    auto op=origem;
    op["nome"]=nome();
    op["rapido"]=velocidade->currentIndex()==1;
    op["ia"]=ia->valores();
    for(const auto& grupo:{legenda->valores(),saida->valores()})
        for(auto [k,v]:grupo.asKeyValueRange()) op[k.toString()]=v;
    op.remove("enviar");
    return op;
}
void Painel::iniciar(qint64 pos) {
    auto op=preferencias();
    op["enviar"]=saida->valores()["enviar"];
    if(op["enviar"].toBool() && QHostAddress(op["host"].toString()).isNull()) {
        erro="Informe o endereço IP do encoder em Saída.";
        atualizar();
        return;
    }
    erro.clear();
    ligado=true;
    pausado=aberto=consultando=semSom=false;
    novoTrecho=true;
    historico->clear();
    grade->linhas.clear();
    grade->base=op["base"].toInt();
    grade->update();
    onda->cursor=onda->progresso=pos;
    metricas={};
    op["g"]=++geracao;
    op["tipo"]="iniciar";
    op["pos"]=pos;
    emit comando(op);
    atualizar();
}
void Painel::terminar() {
    emit comando({{"tipo","parar"},{"id",id()}});
    ++geracao;
    ligado=pausado=aberto=false;
    erro.clear();
    onda->cursor=0;
    onda->update();
    nivel->setValue(0);
    atualizar();
}
void Painel::navegar(qint64 ms) {
    auto alvo=qBound(qint64(0),ms,onda->duracao);
    if(velocidade->currentIndex()) {
        consultando=true;
        onda->cursor=qMin(alvo,onda->progresso);
        for(int i=historico->count()-1;i>=0;--i) {
            auto item=historico->item(i);
            if(item->data(Qt::UserRole).toLongLong()<=onda->cursor) {
                historico->setCurrentRow(i);
                grade->linhas=item->data(Qt::UserRole+2).toStringList();
                grade->update();
                break;
            }
        }
        if(alvo>=onda->progresso) consultando=false;
    } else if(ligado) iniciar(alvo);
    else onda->cursor=alvo;
    onda->update();
}
void Painel::palavra(QJsonObject e) {
    emit publicado(e);
    auto t=e["texto"].toString();
    int n=e["voz"].toInt();
    bool pontuacao=e["tipo"]=="pontuacao";
    if(pontuacao && !historico->count()) return;
    if(!pontuacao && (novoTrecho || e["troca"].toBool() || !historico->count())) {
        auto item=new QListWidgetItem(historico);
        item->setData(Qt::UserRole,e["inicio"].toInteger());
        item->setText(tempo(e["inicio"].toInteger())+"   ·   "+
            (n?QString("Locutor %1").arg(n):"Voz não identificada")+"    "+(e["troca"].toBool()?">> ":"")+t);
        novoTrecho=false;
        if(!velocidade->currentIndex() && historico->count()>5000) delete historico->takeItem(0);
    } else {
        auto item=historico->item(historico->count()-1);
        item->setText(item->text()+(pontuacao?"":" ")+t);
    }
    if(!consultando) historico->scrollToBottom();
}
void Painel::receber(QJsonObject e) {
    auto tipo=e["tipo"].toString();
    if(tipo=="fontes") {
        dispositivos=e["lista"].toArray();
        fontes();
        if(e["indisponivel"].toBool()) fonte->setText("Serviço de áudio indisponível. A análise de WAV continua disponível.");
        return;
    }
    if(tipo=="pronto") {
        pronto=true;
        QStringList lista;
        for(auto v:e["motor"].toObject().value("idiomas").toArray()) lista<<v.toString();
        ia->idiomas(lista);
        atualizar();
        return;
    }
    if(tipo=="offline" || tipo=="erro") {pronto=false;atualizar();return;}
    if(e["id"]!=id()) return;
    if(tipo=="arquivo") {
        if(e["arquivo"]!=origem["arquivo"] || e["canal"]!=origem["canal"]) return;
        erro=e["motivo"].toString();
        onda->duracao=e["duracao"].toInteger();
        onda->picos=e["ondas"].toArray();
        nCanais=e["canais"].toInt(1);
        onda->update();
        fontes();
    } else {
        if(!ligado || e["g"].toInteger()!=geracao) return;
        if(tipo=="preparando") {semSom=e["semSom"].toBool();metricas={};}
        else if(tipo=="semSom") semSom=true;
        else if(tipo=="aberto") {aberto=true;erro.clear();}
        else if(tipo=="parado") {
            erro=e["motivo"].toString();
            ligado=e["recuperar"].toBool();
            if(ligado) {
                ++geracao;
                auto op=saida->valores();
                op["enviar"]=false;
                saida->definir(op);
                novoTrecho=true;
            }
            aberto=pausado=false;
            nivel->setValue(0);
        } else if(tipo=="pausa") pausado=e["pausa"].toBool();
        else if(tipo=="fronteira") {novoTrecho=true;return;}
        else if(tipo=="palavra" || tipo=="pontuacao") {palavra(e);return;}
        else if(tipo=="estado") {
            metricas=e;
            QStringList linhas;
            for(auto v:e["grade"].toArray()) linhas<<v.toString();
            if(!consultando && linhas!=grade->linhas) {grade->linhas=linhas;grade->update();}
            if(historico->count()) historico->item(historico->count()-1)->setData(Qt::UserRole+2,linhas);
            nivel->setValue(qRound(e["nivel"].toDouble()*100));
            int n=e["voz"].toInt();
            voz->setText(n?QString("Locutor %1").arg(n):"Voz não identificada");
            bool rapido=velocidade->currentIndex();
            onda->progresso=e[rapido?"analisado":"pos"].toInteger();
            if(!consultando) onda->cursor=onda->progresso;
            onda->update();
            latencia->setText(rapido?QString("Análise  %1  ·  RTF %2").arg(tempo(onda->progresso))
                .arg(e["rtf"].toDouble(),0,'f',2):QString("Atraso  %1 s").arg(QLocale(QLocale::Portuguese,QLocale::Brazil).toString(e["atraso"].toDouble()/1000,'f',2)));
            conexao->setText(QString("%1   ·   %2 pendentes   ·   %3 descartes   ·   %4 conexões")
                .arg(e["saida"].toString()).arg(e["pendentes"].toInt()).arg(e["descartes"].toInt()).arg(e["conexoes"].toInt()));
        }
    }
    atualizar();
}
void Painel::atualizar() {
    bool wav=!origem["arquivo"].toString().isEmpty();
    linha->setVisible(wav);
    velocidade->setEnabled(!ligado);
    for(int i=1;i<=3;i++) abas->widget(i)->setEnabled(!ligado);
    saida->setEnabled(!ligado);
    acao->setText(ligado?(pausado?"Retomar":"Pausar"):"Iniciar");
    acao->setVisible(!ligado || wav);
    acao->setEnabled(pronto && (!ligado || aberto));
    reiniciar->setVisible(ligado);
    parar->setVisible(ligado);
    bool envio=saida->valores()["enviar"].toBool();
    auto status=ligado?metricas["saida"].toString("Preparando"):envio?"Envio habilitado":"Somente prévia";
    if(!ligado && !envio) conexao->setText("Somente prévia");
    modo->setText(status);
    auto alerta=erro;
    if(alerta.isEmpty() && semSom && ligado) alerta="Sem saída de áudio compatível. A análise continua sem monitoramento.";
    if(alerta.isEmpty() && !ligado && !wav && origem["dispositivo"].toString().isEmpty())
        alerta="Selecione uma fonte em Entrada para começar.";
    aviso->setText(alerta);
    aviso->setVisible(!alerta.isEmpty());
    bool falha=!erro.isEmpty() || status.contains("indisponível") || status.contains("espera");
    emit estado(nome(),falha?(erro.isEmpty()?status:erro):pausado?"Pausada":ligado?"Ativa":"Parada",
                falha?"#ff897d":pausado?"#ffce5a":ligado?"#56efb5":"#87919e");
}
QString Painel::diagnostico() const {
    auto v=[this](QString k){return metricas[k].toInteger();};
    return QString("%1 · %2\nMediana %3 ms  ·  p95 %4 ms  ·  inferência %5 ms  ·  fila %6  ·  perdas %7\n%8")
        .arg(nome(),ligado?"ativa":"parada").arg(v("p50")).arg(v("p95")).arg(v("us")/1000)
        .arg(v("fila")).arg(v("perdas")).arg(conexao->text());
}
}
