#include "componentes.h"
#include <QSvgRenderer>
#include <cmath>

namespace esc {
QString tempo(qint64 ms) {
    auto s=ms/1000;
    return (s>=3600?QString("%1:").arg(s/3600,2,10,QChar('0')):"")+
        QString("%1:%2").arg((s/60)%60,2,10,QChar('0')).arg(s%60,2,10,QChar('0'));
}
QPushButton* botao(const QString& titulo,const QString& nome) {
    auto b=new QPushButton(titulo);
    b->setObjectName(nome);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}
QLabel* rotulo(const QString& texto,const QString& nome) {
    auto l=new QLabel(texto);
    l->setObjectName(nome);
    l->setTextFormat(Qt::PlainText);
    return l;
}
QWidget* rolagem(QWidget* corpo) {
    auto scroll=new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(corpo);
    return scroll;
}
QIcon icone(const QString& nome) {
    QSvgRenderer svg(":/icons/"+nome+".svg");
    QPixmap p(96,96);
    p.fill(Qt::transparent);
    QPainter pintor(&p);
    svg.render(&pintor);
    return QIcon(p);
}

Grade::Grade() {
    setAccessibleName("Prévia CEA-608");
    setMinimumHeight(125);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
}
void Grade::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(Qt::black);
    p.setPen(Qt::NoPen);
    p.drawRoundedRect(rect(),9,9);
    p.setPen(Qt::white);
    QFont f=QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setBold(true);
    f.setPixelSize(100);
    QFontMetricsF m(f);
    double fator=qMin((width()-36)/(32*m.horizontalAdvance('M')), (height()-20)/(15*m.height()));
    f.setPixelSize(qMax(6,int(100*fator)));
    p.setFont(f);
    const auto escala=qBound(1.0,(width()-40)/(32.0*QFontMetricsF(f).horizontalAdvance('M')),1.5);
    p.translate(20,0);
    p.scale(escala,1.0);
    int passo=p.fontMetrics().height();
    int topo=(height()-passo*15)/2;
    for(int i=0;i<linhas.size();++i)
        p.drawText(0,topo+(base-linhas.size()+i)*passo+p.fontMetrics().ascent(),linhas[i]);
}

Onda::Onda() {
    setMinimumHeight(82);
    setMaximumHeight(134);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    setAccessibleName("Linha do tempo. Use as setas para buscar cinco segundos.");
}
qint64 Onda::inicio() const {
    return qBound(qint64(0),cursor-duracao/(2*zoom),duracao-duracao/zoom);
}
void Onda::paintEvent(QPaintEvent*) {
    QPainter p(this);
    int h=height()-29;
    const auto de=inicio(), intervalo=qMax<qint64>(1,duracao/zoom);
    p.setPen(QColor("#696f79"));
    p.drawLine(0,h,width(),h);
    for(int i=0;i<width();i+=4) {
        auto ms=de+i*intervalo/width();
        int j=int(ms*picos.size()/qMax<qint64>(1,duracao));
        int a=qMax(1,int(std::sqrt(picos.at(j).toDouble())*h*.48));
        p.setPen(QPen(ms<=progresso?QColor("#58edb3"):QColor("#737c89"),2));
        p.drawLine(i,h/2-a,i,h/2+a);
        if(i%40==0) p.drawLine(i,h,i,h+4);
    }
    p.setPen(Qt::white);
    int x=int((cursor-de)*width()/intervalo);
    p.drawLine(x,0,x,h);
    p.drawText(0,height()-3,tempo(cursor));
    p.drawText(rect(),Qt::AlignRight|Qt::AlignBottom,tempo(duracao));
    if(hasFocus()) {
        p.setPen(QColor("#55edb3"));
        p.drawRect(rect().adjusted(0,0,-1,-1));
    }
}
void Onda::mousePressEvent(QMouseEvent* e) {
    ir(inicio()+qint64(e->position().x()*duracao/zoom/width()));
}
void Onda::keyPressEvent(QKeyEvent* e) {
    if(e->key()==Qt::Key_Left || e->key()==Qt::Key_Right) ir(cursor+(e->key()==Qt::Key_Left?-5000:5000));
    else QWidget::keyPressEvent(e);
}

class SeletorDispositivo:public QWidget {
    const QStringList tipos{"CPU","CUDA","Vulkan"};
    QButtonGroup* opcoes=new QButtonGroup(this);
    QComboBox* placas=new QComboBox;
    QLabel* detalhe=rotulo({},"detalhe");
    QJsonArray disponiveis;

    void listar(int tipo,int indice=-1) {
        opcoes->button(tipo)->setChecked(true);
        placas->clear();
        for(int i=0;i<disponiveis.size();++i) {
            const auto placa=disponiveis.at(i).toObject();
            if(placa["backend"]==tipos[tipo])
                placas->addItem(QString("GPU %1 · %2").arg(i).arg(placa["nome"].toString()),i);
        }
        if(placas->count()) placas->setCurrentIndex(qMax(0,placas->findData(indice)));
        placas->setVisible(placas->count()>1);
        detalhe->setText(placas->count()==1 ? disponiveis.at(valor()).toObject()["nome"].toString() : QString());
        detalhe->setVisible(!detalhe->text().isEmpty());
    }
public:
    SeletorDispositivo() {
        auto coluna=new QVBoxLayout(this);
        coluna->setContentsMargins(0,0,0,0);
        auto linha=new QHBoxLayout;
        for(int i=0;i<tipos.size();++i) {
            auto b=botao(i==0?"CPU":"GPU ("+tipos[i]+")","dispositivo");
            b->setCheckable(true);
            b->setAutoDefault(false);
            opcoes->addButton(b,i);
            linha->addWidget(b,1);
        }
        coluna->addLayout(linha);
        placas->setAccessibleName("Placa de vídeo");
        placas->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        coluna->addWidget(placas);
        detalhe->setWordWrap(true);
        coluna->addWidget(detalhe);
        connect(opcoes,&QButtonGroup::idClicked,this,[this](int tipo){listar(tipo,valor());});
        atualizar({},-1);
    }
    int valor() const {return placas->currentIndex()<0 ? -1 : placas->currentData().toInt();}
    void definir(int indice) {
        const auto tipo=tipos.indexOf(disponiveis.at(indice).toObject()["backend"].toString());
        listar(qMax(0,int(tipo)),indice);
    }
    void atualizar(const QJsonArray& gpus,int indice) {
        disponiveis=gpus;
        for(int i=1;i<tipos.size();++i) {
            bool disponivel=false;
            for(auto placa:gpus) if(placa.toObject()["backend"]==tipos[i]) disponivel=true;
            auto b=opcoes->button(i);
            b->setEnabled(disponivel);
            b->setToolTip(disponivel ? QString() : tipos[i]+" indisponível. Confira o pacote, a placa e o driver.");
            b->setAccessibleDescription(b->toolTip());
        }
        definir(indice);
    }
};

Editor::Editor(bool compartilhado):form(new QFormLayout(this)),global(compartilhado) {
    form->setContentsMargins(4,12,12,8);
    form->setSpacing(12);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
}
QSpinBox* Editor::inteiro(QString k,QString titulo,int de,int ate,int padrao,QString unidade) {
    auto b=new QSpinBox;
    b->setRange(de,ate);
    b->setValue(padrao);
    b->setSuffix(unidade.isEmpty()?"":" "+unidade);
    form->addRow(titulo,b);
    campos[k]=b;
    padroes[k]=padrao;
    return b;
}
QCheckBox* Editor::opcao(QString k,QString titulo,bool padrao) {
    auto b=new QCheckBox(titulo);
    b->setChecked(padrao);
    form->addRow(b);
    campos[k]=b;
    padroes[k]=padrao;
    return b;
}
QLineEdit* Editor::linha(QString k,QString titulo) {
    auto b=new QLineEdit;
    form->addRow(titulo,b);
    campos[k]=b;
    padroes[k]="";
    return b;
}
QComboBox* Editor::lista(const QString& k,QString titulo,QStringList nomes,QVariant padrao) {
    auto b=new QComboBox;
    b->addItems(nomes);
    b->setCurrentText(padrao.toString());
    form->addRow(titulo,b);
    campos[k]=b;
    padroes[k]=padrao.toString();
    return b;
}
void Editor::parametros() {
    auto busca=new QLineEdit;
    busca->setPlaceholderText("Pesquisar por nome ou chave do SDK");
    busca->setClearButtonEnabled(true);
    form->addRow(busca);
    if(global) {
        dispositivo=new SeletorDispositivo;
        dispositivo->setObjectName(chave(dispositivoMotor));
        dispositivo->setToolTip(dispositivoMotor.chave+"\n"+dispositivoMotor.ajuda+"\nAo recarregar o motor.");
        form->addRow(dispositivoMotor.nome,dispositivo);
        form->labelForField(dispositivo)->setToolTip(dispositivo->toolTip());
        campos["gpu"]=dispositivo;
        padroes["gpu"]=dispositivoMotor.padrao;
        opcao("enable","Detectar fim de fala",true)->setToolTip("asr.endpointing.enable · padrão do SDK desligado");
        auto lote=opcao("enabled","Agrupar inferências em lote",false);
        lote->setToolTip("asr.batching.enabled · aumenta a espera para agrupar fluxos");
        connect(lote,&QCheckBox::toggled,this,&Editor::dependencias);
        auto preset=lista("preset","Perfil de voz",{"Manual","v3-streaming","v3-offline"},"Manual");
        preset->setToolTip("asr.diar.preset · um perfil substitui os ajustes manuais");
        connect(preset,&QComboBox::currentIndexChanged,this,&Editor::dependencias);
    } else {
        auto idioma=lista("language_code","Idioma",{idiomaPadrao,"pt-BR","pt-PT","en-US"},idiomaPadrao);
        idioma->setObjectName("language_code");
        idioma->setToolTip("language_code · ao iniciar a instância\n"
                           "Em auto (padrão), o modelo identifica o idioma. Fixe um idioma se a detecção falhar.\n"
                           "A escolha pode mudar a pontuação que o modelo produz, inclusive as vírgulas.");
        auto frases=new QPlainTextEdit;
        frases->setMaximumHeight(105);
        frases->setPlaceholderText("Uma expressão ou nome próprio por linha");
        frases->setToolTip("speech_contexts[].phrases · termos com reforço comum");
        form->addRow("Vocabulário",frases);
        campos["phrases"]=frases;
        padroes["phrases"]="";
    }
    for(const auto& p:(global?globais:locais)) {
        if(chave(p)=="gpu") continue;
        QWidget* campo;
        if(chave(p)=="rnnt_right_context") {
            auto b=new QComboBox;
            for(int r:{-1,0,1,3,6,13}) b->addItem(r<0?"Máximo do modelo":
                QString("%1  ·  %2 ms").arg(r).arg(80*(1+r)),r);
            b->setCurrentIndex(b->findData(int(p.padrao)));
            campo=b;
            campos[chave(p)]=b;
            padroes[chave(p)]=p.padrao;
            form->addRow(p.nome,b);
        } else if(p.decimal) {
            auto b=new QDoubleSpinBox;
            b->setRange(p.minimo,p.maximo);
            b->setSingleStep(.1);
            b->setValue(p.padrao);
            campos[chave(p)]=b;
            padroes[chave(p)]=p.padrao;
            form->addRow(p.nome,b);
            campo=b;
        } else campo=inteiro(chave(p),p.nome,p.minimo,p.maximo,p.padrao,p.unidade);
        campo->setToolTip(p.descricao()+(global?"\nAo recarregar o motor.":"\nAo iniciar a instância."));
        form->labelForField(campo)->setToolTip(campo->toolTip());
        campo->setObjectName(chave(p));
    }
    connect(busca,&QLineEdit::textChanged,this,[this](QString termo) {
        for(auto [k,w]:campos.asKeyValueRange()) {
            auto l=qobject_cast<QLabel*>(form->labelForField(w));
            QString nome=l?l->text():qobject_cast<QCheckBox*>(w)->text();
            form->setRowVisible(w,(nome+k+w->toolTip()).contains(termo,Qt::CaseInsensitive));
        }
    });
    auto reset=botao("Restaurar padrões de IA","");
    form->addRow(reset);
    connect(reset,&QPushButton::clicked,this,&Editor::restaurar);
    dependencias();
}
void Editor::dependencias() {
    if(!global) return;
    for(const auto& p:globais) {
        auto w=campos.value(chave(p));
        if(!w) continue;
        if(p.chave.startsWith("asr.batching.")) w->setEnabled(static_cast<QCheckBox*>(campos["enabled"])->isChecked());
        if(p.chave.startsWith("asr.diar.")) w->setEnabled(static_cast<QComboBox*>(campos["preset"])->currentIndex()==0);
    }
}
void Editor::atualizarDispositivos(const QJsonArray& placas,int indice) {
    if(dispositivo) dispositivo->atualizar(placas,indice);
}
void Editor::idiomas(QStringList nomes) {
    auto b=static_cast<QComboBox*>(campos["language_code"]);
    QString antes=b->currentText();
    nomes.sort();
    b->clear();
    b->addItems(nomes);
    b->setCurrentText(antes);
}
void Editor::definir(const QJsonObject& valores) {
    for(auto [k,w]:campos.asKeyValueRange()) {
        auto v=valores.contains(k)?valores.value(k):padroes.value(k);
        if(w==dispositivo) dispositivo->definir(v.toInt(-1));
        else if(auto b=qobject_cast<QDoubleSpinBox*>(w)) b->setValue(v.toDouble());
        else if(auto b=qobject_cast<QSpinBox*>(w)) b->setValue(v.toInt());
        else if(auto b=qobject_cast<QLineEdit*>(w)) b->setText(v.toString());
        else if(auto b=qobject_cast<QCheckBox*>(w)) b->setChecked(v.toBool());
        else if(auto b=qobject_cast<QPlainTextEdit*>(w)) b->setPlainText(v.toString());
        else if(auto b=qobject_cast<QComboBox*>(w)) {
            if(k=="rnnt_right_context") {b->setCurrentIndex(b->findData(v.toInt()));continue;}
            auto s=v.toString();
            if(k=="preset" && s.isEmpty()) s="Manual";
            if(k=="language_code" && !s.isEmpty() && b->findText(s)<0) b->addItem(s);
            b->setCurrentText(s);
        }
    }
    dependencias();
}
QJsonObject Editor::valores() const {
    QJsonObject r;
    for(auto [k,w]:campos.asKeyValueRange()) {
        if(w==dispositivo) r[k]=dispositivo->valor();
        else if(auto b=qobject_cast<QDoubleSpinBox*>(w)) r[k]=b->value();
        else if(auto b=qobject_cast<QSpinBox*>(w)) r[k]=b->value();
        else if(auto b=qobject_cast<QLineEdit*>(w)) r[k]=b->text().trimmed();
        else if(auto b=qobject_cast<QCheckBox*>(w)) r[k]=b->isChecked();
        else if(auto b=qobject_cast<QPlainTextEdit*>(w)) r[k]=b->toPlainText();
        else if(auto b=qobject_cast<QComboBox*>(w)) {
            if(k=="rnnt_right_context") r[k]=b->currentData().toInt();
            else r[k]=b->currentText()=="Manual"?"":b->currentText();
        }
    }
    return r;
}
void Editor::restaurar() {definir(padroes);}
}
