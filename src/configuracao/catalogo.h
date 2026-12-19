#pragma once
#include <QJsonObject>
#include <QStringList>

namespace esc {
inline const QString idiomaPadrao = QStringLiteral("auto");

struct Parametro {
    QString chave,nome,ajuda,unidade;
    double sdk,padrao,minimo,maximo;
    bool decimal=false;
    QString id() const {return chave.section('.',-1);}
    QString descricao() const {
        return QString("%1\n%2\nFaixa de %3 a %4 %5. Padrão do SDK %6. Padrão do Escutenus %7.")
            .arg(chave,ajuda).arg(minimo).arg(maximo).arg(unidade).arg(sdk).arg(padrao);
    }
};
inline const Parametro dispositivoMotor{
    "asr.backend.gpu","Dispositivo","A CPU é o padrão. CUDA e Vulkan dependem do pacote instalado, da placa e do driver.","índice",0,-1,-1,15};
inline const QList<Parametro> globais{
    dispositivoMotor,
    {"asr.backend.threads","Threads de CPU","Zero usa a seleção automática. Mais threads aumentam a disputa entre fluxos.","threads",0,4,0,128},
    {"asr.streaming.rnnt_right_context","Contexto à direita","−1 usa o máximo do modelo. Cada quadro acrescenta 80 ms à janela RNNT.","quadros",1,3,-1,13},
    {"asr.endpointing.stop_history_eou_ms","Silêncio global","Silêncio antes do fechamento da fala quando a detecção está ligada.","ms",800,800,80,15000},
    {"asr.decoder.boosting_tree_alpha","Peso do vocabulário","Zero desativa o viés de reconhecimento. Pesos altos favorecem inserções.","",1,1,0,10,true},
    {"asr.decoder.boosting_max_boost","Reforço máximo","Limita o peso de cada expressão para evitar repetições.","",5,5,0,20,true},
    {"asr.decoder.boosting_depth_scaling","Escala de profundidade","Aumenta o peso dos tokens seguintes de uma expressão.","",2,2,0,10,true},
    {"asr.diar.chunk","Bloco de voz","Blocos maiores aumentam o tempo para identificar a voz.","quadros",13,26,1,264},
    {"asr.diar.right_context","Voz · contexto futuro","Aumenta a janela de atribuição de locutores.","quadros",1,1,0,80},
    {"asr.diar.left_context","Voz · contexto anterior","Amplia a consulta ao histórico de voz.","quadros",0,0,0,80},
    {"asr.diar.fifo","Fila de voz","Retém segmentos recentes para atualizar vozes.","quadros",80,32,0,200},
    {"asr.diar.spkcache","Memória de vozes","Mais histórico aumenta o uso de memória.","quadros",264,128,128,320},
    {"asr.diar.update_period","Atualização das vozes","Período entre revisões do histórico de locutores.","quadros",40,40,1,264},
    {"asr.batching.max_batch_size","Tamanho do lote","Limita itens por operação neural, com lote ativado.","itens",1024,1024,1,1024},
    {"asr.batching.max_queue_delay_us","Espera do lote","Tempo máximo para formar um lote. Aumenta a latência.","µs",5000,5000,0,100000},
    {"asr.batching.max_queue_depth","Fila do lote","Limita trabalhos pendentes por estágio neural.","itens",2048,2048,1,8192},
    {"asr.batching.state_arena_slots","Estados residentes","Reserve pelo menos uma posição por fluxo com lote ativo.","posições",16,16,1,128},
    {"asr.postproc.cpu_workers","Pós-processamento","Threads para tratar as hipóteses finais.","threads",2,2,1,16},
    {"asr.postproc.max_queue_depth","Fila de finalização","Limite de resultados aguardando pós-processamento.","itens",64,64,1,1024}
};
inline const QList<Parametro> locais{
    {"speech_contexts[].boost","Reforço","Aumenta a probabilidade dos termos informados até o limite global.","",0,2,0,10,true},
    {"stop_history_eou_ms","Silêncio da instância","Valores até zero herdam o silêncio global. Requer detecção de fim de fala.","ms",-1,-1,-1,15000}
};
inline QString chave(const Parametro& p) {
    return p.chave=="asr.postproc.max_queue_depth"?"postproc_depth":p.id();
}

inline QJsonObject opcoesMotor(QJsonObject personalizadas) {
    for(const auto& p:globais) {
        const auto k=chave(p);
        if(!personalizadas.contains(k)) personalizadas[k]=p.padrao;
    }
    return personalizadas;
}
}
