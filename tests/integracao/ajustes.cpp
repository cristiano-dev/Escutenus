#include "motor/nemo/adaptador.h"
#include <QCoreApplication>
#include <QDebug>
using namespace esc;

int main(int argc, char** argv) {
    QCoreApplication app(argc,argv);
    const QJsonObject ajustes{
        {"gpu",-1},{"threads",2},{"rnnt_right_context",3},{"enable",true},{"stop_history_eou_ms",560},
        {"boosting_tree_alpha",1.25},{"boosting_max_boost",4.5},{"boosting_depth_scaling",1.5},
        {"enabled",true},{"max_batch_size",8},{"max_queue_delay_us",1000},{"max_queue_depth",64},
        {"state_arena_slots",4},{"cpu_workers",1},{"postproc_depth",16},{"preset",""},
        {"chunk",12},{"left_context",1},{"right_context",2},{"fifo",72},{"spkcache",256},{"update_period",32}};
    Motor motor(app.arguments().at(1),ajustes);
    auto configurado=motor.identidade()["efetivos"].toObject();
    if(configurado!=ajustes) {qWarning()<<"Os parâmetros globais não chegaram ao reconhecedor.";return 1;}
    QJsonObject a,b;
    auto primeiro=motor.abrir({{"language_code","pt-BR"},{"stop_history_eou_ms",600},
                               {"phrases","Escutenus\nSão Paulo"},{"boost",3.5}},&a);
    auto segundo=motor.abrir({{"language_code","pt-PT"}},&b);
    if(a["quantidade"]!=2 || a["language_code"]!="pt-BR" || a["boost"]!=3.5 ||
       a["stop_history_eou_ms"]!=600 || b.contains("boost") || b["language_code"]!="pt-PT" ||
       b["stop_history_eou_ms"]!=-1 || !b["enable_word_time_offsets"].toBool() ||
       !b["enable_speaker_diarization"].toBool() ||
       !a["enable_automatic_punctuation"].toBool() || !b["enable_automatic_punctuation"].toBool()) return 2;
    primeiro(QByteArray(16000*4,0),16000,true);
    segundo(QByteArray(48000*4,0),48000,true);
    QJsonObject padrao;
    auto terceiro=motor.abrir({},&padrao);
    if(padrao["language_code"]!="auto" || !padrao["enable_automatic_punctuation"].toBool()) return 3;
    terceiro(QByteArray(16000*4,0),16000,true);
    return 0;
}
