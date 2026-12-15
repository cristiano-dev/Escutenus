#include "evertz.h"
#include <QHostAddress>

namespace esc {
Evertz::Evertz(QSet<QString>& destinos):reservas(destinos) {
    tempo.start();
    socket.setReadBufferSize(8192);
    connect(&socket,&QTcpSocket::readyRead,this,&Evertz::receber);
    connect(&socket,&QTcpSocket::connected,this,[this]{
        ++conexoes;
        fase=Fase::Aguardando;
        prazoConfirmacao=tempo.elapsed()+2000;
        resposta.clear();
        falha.clear();
        telnet=false;
        pausado=false;
        negociacao=0;
        if(socket.write(cabecalho)!=cabecalho.size()) socket.abort();
    });
    connect(&socket,&QTcpSocket::disconnected,this,[this]{
        tentar=tempo.elapsed()+1000;
        descartes+=fila.size();
        fila.clear();
    });
}

Evertz::~Evertz() {
    desligar();
}

void Evertz::desligar() {
    socket.disconnect(this);
    if(socket.state()==QTcpSocket::ConnectedState) {
        if(fase!=Fase::Aguardando) socket.write(QByteArray(1,3));
        // A sessão pode destruir o socket neste mesmo ciclo, sem outro evento de escrita.
        socket.flush();
        socket.disconnectFromHost();
    } else if(socket.state()==QTcpSocket::ConnectingState) socket.abort();
    if(!chave.isEmpty()) reservas.remove(chave);
    chave.clear();
    fila.clear();
}

bool Evertz::abrir(const QJsonObject& op,const QByteArray& comandos) {
    if (!op["enviar"].toBool() || op["rapido"].toBool()) return true;
    int cc=op["cc"].toInt(1);
    porta=op["porta"].toInt(23);
    if(!ip.setAddress(op["host"].toString()) || porta<1 || porta>65535 || cc<1 || cc>4) return false;
    auto destino=ip.toString()+"/"+QString::number(porta)+"/"+QString::number(cc);
    if(reservas.contains(destino)) return false;
    chave=destino;
    reservas.insert(chave);
    idade=qBound(100,op["idade"].toInt(5000),60000);
    intervalo=1000/qBound(1,op["ritmo"].toInt(25),29);
    reconectar=op["reconectar"].toBool(true);
    cabecalho=QByteArray(1,1)+"3 4 C"+QByteArray::number(cc)+"\r";
    inicio=comandos;
    atualizar();
    return true;
}

void Evertz::falhar(const QString& motivo) {
    falha=motivo;
    socket.abort();
}

void Evertz::receber() {
    // IAC DO/WILL e subnegociação podem atravessar leituras TCP.
    for(unsigned char b:socket.readAll()) {
        if(negociacao==255) {
            negociacao=b==250?250:((b==251 || b==253 || b==252 || b==254)?b:0);
        } else if(negociacao==250) {
            if(b==255) negociacao=240;
        } else if(negociacao==240) negociacao=b==240?0:250;
        else if(negociacao) {
            if(negociacao==251 || negociacao==253) {
                QByteArray recusa(1,char(255));
                recusa+=char(negociacao==251?254:252);
                recusa+=char(b);
                socket.write(recusa);
            }
            negociacao=0;
        } else if(b==255) {
            telnet=true;
            negociacao=255;
        }
        else if(b==19) pausado=true;
        else if(b==17) pausado=false;
        else if(fase==Fase::Aguardando) {
            if(resposta.isEmpty() && (b=='\r' || b=='\n')) continue;
            resposta+=char(b);
            // O asterisco que encerra uma recusa não confirma o modo direto.
            if(resposta=="*") fase=Fase::Confirmado;
            else if(resposta=="BUSY\r\n") return falhar("destino ocupado");
            else if(resposta=="?\r\n*") return falhar("o destino recusou o comando");
            else if(resposta.size()>=64) return falhar("resposta inválida");
        }
    }
}

void Evertz::adicionar(QByteArray pares,qint64 atraso) {
    if(chave.isEmpty() || pares.isEmpty()) return;
    if(fila.size()>=128) {fila.dequeue();++descartes;}
    fila.enqueue({pares,tempo.elapsed()-atraso});
}

void Evertz::atualizar() {
    if(chave.isEmpty()) return;
    auto agora=tempo.elapsed();
    while(!fila.isEmpty() && agora-fila.head().instante>idade) {fila.dequeue();++descartes;}
    if(socket.state()==QTcpSocket::UnconnectedState && agora>=tentar && (!tentou || reconectar)) {
        tentou=true;
        tentar=agora+1500;
        socket.connectToHost(ip,porta);
    }
    if(socket.state()!=QTcpSocket::ConnectedState) return;
    if(fase==Fase::Aguardando) {
        if(agora>=prazoConfirmacao) falhar("sem resposta");
        return;
    }
    if(pausado || socket.bytesToWrite()>256) return;
    if(fase==Fase::Confirmado) {
        if(socket.write(inicio)!=inicio.size()) {socket.abort();return;}
        fase=Fase::Enviando;
    }
    if(fila.isEmpty() || agora<envio) return;
    auto& bytes=fila.head().pares;
    auto par=bytes.left(2);
    if(telnet) par.replace(QByteArray(1,char(255)),QByteArray(2,char(255)));
    if(socket.write(par)!=par.size()) {socket.abort();return;}
    bytes.remove(0,2);
    if(bytes.isEmpty()) fila.dequeue();
    envio=agora+intervalo;
}

QString Evertz::estado() const {
    if(chave.isEmpty()) return "Somente prévia";
    if(!falha.isEmpty()) return "Evertz indisponível · "+falha;
    if(socket.state()!=QTcpSocket::ConnectedState) return "Evertz indisponível";
    if(fase==Fase::Aguardando) return "Aguardando confirmação do Evertz";
    return pausado?"Evertz em espera":"Evertz conectado";
}
}
