// Somente para bancada autorizada. Mede níveis sem gravar ou enviar áudio.
#include "audio/captura.h"
#include <QCoreApplication>
#include <QTextStream>
#include <QThread>

int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    const auto args=app.arguments();
    QTextStream saida(stdout);
    const int segundos=args.size()==3?args[2].toInt():10;
    if(args.size()<2 || args.size()>3 || segundos<1 || segundos>10 ||
       !args[1].startsWith("sdi:") || qEnvironmentVariableIsSet("ESC_SEM_AUDIO_FISICO")) {
        saida<<"Uso em bancada autorizada: medir_sdi sdi:ID [1 a 10 segundos] com o áudio físico habilitado\n";
        return 2;
    }
    QJsonObject selecionada;
    for(const auto& item:esc::listarSdi()) {
        auto placa=item.toObject();
        if(placa["id"]==args[1]) selecionada=placa;
    }
    if(selecionada.isEmpty()) {
        saida<<"Placa não encontrada\n";
        return 2;
    }
    int blocos=0;
    QVector<float> picos;
    QElapsedTimer tempo;
    tempo.start();
    {
        esc::Captura fonte(selecionada);
        if(!fonte.formato.isValid()) {
            saida<<fonte.erro<<'\n';
            return 3;
        }
        picos.resize(fonte.formato.channelCount());
        saida<<selecionada["nome"].toString()<<" · "<<picos.size()<<" canais · "
             <<fonte.formato.sampleRate()<<" Hz · "<<8*fonte.formato.bytesPerSample()<<" bits"<<Qt::endl;
        while(tempo.elapsed()<segundos*1000) {
            if(!fonte.consultar()) {
                saida<<"Sinal ausente ou descontínuo após "<<tempo.elapsed()<<" ms e "<<blocos<<" blocos\n";
                return 4;
            }
            if(!fonte.dados.isEmpty()) {
                ++blocos;
                for(int canal=0;canal<picos.size();++canal)
                    picos[canal]=qMax(picos[canal],esc::extrair(fonte.dados,fonte.formato,canal).pico);
            }
            QThread::msleep(5);
        }
    }
    saida<<blocos<<" blocos de 80 ms em "<<tempo.elapsed()<<" ms\n";
    bool sinal=false;
    for(int i=0;i<picos.size();++i) {
        saida<<"Canal "<<i+1<<" · pico linear "<<picos[i]<<'\n';
        sinal|=picos[i]>0;
    }
    return blocos && sinal?0:5;
}
