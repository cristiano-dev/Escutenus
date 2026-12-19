#include "adaptador.h"
#include "manifesto.h"
#include "configuracao/catalogo.h"
#include "recognizer.h"
#include "ggml-backend.h"
#include <QCryptographicHash>
#include <QDir>
#include <QJsonDocument>
#include <atomic>
#include <cstring>

namespace esc {
namespace asr = nemo_speech::asr;
namespace {
QJsonArray placasDoMotor(const asr::Recognizer& rec) {
    // Mesma ordem de índices do BackendManager do NeMo, incluindo GPUs integradas.
    const auto backend=rec.model()->backend_manager().gpu_backend_handle();
    const auto ativa=backend ? ggml_backend_get_device(backend) : nullptr;
    QJsonArray placas;
    int indiceAtivo=-1;
    for(size_t i=0;i<ggml_backend_dev_count() && placas.size()<=dispositivoMotor.maximo;++i) {
        const auto placa=ggml_backend_dev_get(i);
        const auto tipo=ggml_backend_dev_type(placa);
        if(tipo!=GGML_BACKEND_DEVICE_TYPE_GPU && tipo!=GGML_BACKEND_DEVICE_TYPE_IGPU) continue;
        if(placa==ativa) indiceAtivo=int(placas.size());
        const auto registro=ggml_backend_dev_backend_reg(placa);
        placas.append(QJsonObject{{"backend",QString::fromUtf8(ggml_backend_reg_name(registro))},
                                  {"nome",QString::fromUtf8(ggml_backend_dev_description(placa))}});
    }
    if(indiceAtivo!=rec.config().backend.gpu)
        throw std::runtime_error("O dispositivo ativo não corresponde ao solicitado.");
    return placas;
}

std::string verificar(const QString& pasta, const QJsonObject& modelo) {
    QFile f(QDir(pasta).filePath(modelo["file"].toString()));
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!f.open(QFile::ReadOnly) || f.size() != modelo["bytes"].toInteger() ||
        !hash.addData(&f) || hash.result().toHex() != modelo["sha256"].toString().toLatin1())
        throw std::runtime_error(("Modelo ausente ou corrompido: " + modelo["file"].toString()).toStdString());
    return f.fileName().toStdString();
}

QJsonObject converter(const asr::Result& r) {
    QJsonArray palavras;
    QString texto;
    if (!r.alternatives.empty()) {
        const auto& a = r.alternatives.front();
        texto = QString::fromStdString(a.transcript);
        for (const auto& w : a.words)
            palavras.append(QJsonArray{QString::fromStdString(w.word), w.start_time, w.end_time, w.speaker_tag});
    }
    return {{"final",r.is_final},{"texto",texto},{"palavras",palavras},
            {"pontuacao",QString::fromStdString(r.late_punctuation)},{"ms",qRound64(1000.0*r.audio_processed)}};
}
}

struct Motor::Impl {
    QJsonObject info;
    std::unique_ptr<asr::Recognizer> reconhecedor;
    std::atomic_int abertos{};
};

Motor::Motor(const QString& pasta, const QJsonObject& ajustes) : impl(std::make_shared<Impl>()) {
    const auto a=opcoesMotor(ajustes);
    for(const auto& p:globais) {
        if(!a.contains(chave(p))) continue;
        auto v=a.value(chave(p));
        double n=v.toDouble();
        if(!v.isDouble() || n<p.minimo || n>p.maximo || (!p.decimal && n!=int(n)))
            throw std::invalid_argument(("Valor inválido para "+p.nome).toStdString());
    }
    if(!QList<int>{-1,0,1,3,6,13}.contains(a["rnnt_right_context"].toInt(1)))
        throw std::invalid_argument("Contexto RNNT incompatível com o modelo.");
    auto lock = QJsonDocument::fromJson(manifesto).object();
    auto modelos = lock["models"].toObject();
    asr::RecognizerConfig c;
    c.model.path = verificar(pasta, modelos["asr"].toObject());
    c.diar.model_path = verificar(pasta, modelos["speakers"].toObject());
    c.backend.gpu = a["gpu"].toInt(-1);
    c.backend.threads = a["threads"].toInt(4);
    c.streaming.rnnt_right_context = a["rnnt_right_context"].toInt(1);
    c.endpointing.enable = a["enable"].toBool(true);
    c.endpointing.stop_history_eou_ms = a["stop_history_eou_ms"].toDouble(800);
    c.decoder.boosting_tree_alpha = a["boosting_tree_alpha"].toDouble(1);
    c.decoder.boosting_max_boost = a["boosting_max_boost"].toDouble(5);
    c.decoder.boosting_depth_scaling = a["boosting_depth_scaling"].toDouble(2);
    c.batching.enabled = a["enabled"].toBool();
    c.batching.max_batch_size = a["max_batch_size"].toInt(1024);
    c.batching.max_queue_delay_us = a["max_queue_delay_us"].toInt(5000);
    c.batching.max_queue_depth = a["max_queue_depth"].toInt(2048);
    c.batching.state_arena_slots = a["state_arena_slots"].toInt(16);
    c.diar.preset = a["preset"].toString().toStdString();
    auto& g = c.diar.geometry;
    g.chunk_len = a["chunk"].toInt(-1);
    g.chunk_right_context = a["right_context"].toInt(-1);
    g.chunk_left_context = a["left_context"].toInt(-1);
    g.fifo_len = a["fifo"].toInt(-1);
    g.spkcache_len = a["spkcache"].toInt(-1);
    g.spkcache_update_period = a["update_period"].toInt(-1);
    c.postproc.cpu_workers = a["cpu_workers"].toInt(2);
    c.postproc.max_queue_depth = a["postproc_depth"].toInt(64);
    c.log_status = false;
    impl->reconhecedor = std::make_unique<asr::Recognizer>(c);
    auto& rec = *impl->reconhecedor;
    if (!rec.model() || !rec.diar_model() || !rec.supports_streaming() ||
        !rec.supports_speaker_diarization() || !rec.supports_word_timestamps() || rec.sample_rate()!=16000)
        throw std::runtime_error("O motor não oferece os recursos exigidos.");
    const auto& efetiva=rec.config();
    auto geo=rec.diar_model()->resolved_geometry(efetiva.diar.resolved_geometry());
    const auto& diar=rec.diar_model()->cfg();
    geo.validate(diar.num_speakers,diar.scoring.sil_frames_per_spk,diar.encoder.pos_emb_max_len);
    QJsonObject recebidos{
        {"gpu",efetiva.backend.gpu},{"threads",efetiva.backend.threads},
        {"rnnt_right_context",efetiva.streaming.rnnt_right_context},
        {"enable",efetiva.endpointing.enable},{"stop_history_eou_ms",efetiva.endpointing.stop_history_eou_ms},
        {"boosting_tree_alpha",efetiva.decoder.boosting_tree_alpha},
        {"boosting_max_boost",efetiva.decoder.boosting_max_boost},
        {"boosting_depth_scaling",efetiva.decoder.boosting_depth_scaling},
        {"enabled",efetiva.batching.enabled},{"max_batch_size",efetiva.batching.max_batch_size},
        {"max_queue_delay_us",efetiva.batching.max_queue_delay_us},
        {"max_queue_depth",efetiva.batching.max_queue_depth},
        {"state_arena_slots",efetiva.batching.state_arena_slots},
        {"cpu_workers",efetiva.postproc.cpu_workers},{"postproc_depth",efetiva.postproc.max_queue_depth},
        {"preset",QString::fromStdString(efetiva.diar.preset)},{"chunk",geo.chunk_len},
        {"left_context",geo.chunk_left_context},{"right_context",geo.chunk_right_context},
        {"fifo",geo.fifo_len},{"spkcache",geo.spkcache_len},{"update_period",geo.spkcache_update_period}};
    QJsonArray idiomas;
    for (const auto& lang: rec.supported_languages()) idiomas.append(QString::fromStdString(lang));
    impl->info = {{"efetivos",recebidos},{"versao",lock["sdk"].toObject()["version"]},{"modelos",modelos},{"idiomas",idiomas},
                  {"lote",rec.config().batching.enabled},{"threads",rec.config().backend.threads},
                  {"gpu",rec.config().backend.gpu},{"gpus",placasDoMotor(rec)},
                  {"reconhecedores",int(bool(impl->reconhecedor))},
                  {"asr",int(bool(rec.model()))},{"diar",int(bool(rec.diar_model()))}};
}

QJsonObject Motor::identidade() const {
    auto info = impl->info;
    info["abertos"] = impl->abertos.load();
    return info;
}

Processar Motor::abrir(const QJsonObject& a,QJsonObject* recebidos) {
    asr::AsrRequestOptions o;
    o.enable_word_time_offsets = o.enable_speaker_diarization = true;
    // Sem esta opção o SDK remove os sinais e a capitalização nativos do texto final.
    o.enable_automatic_punctuation = true;
    o.language_code = a["language_code"].toString(idiomaPadrao).toStdString();
    o.stop_history_eou_ms = a["stop_history_eou_ms"].toDouble(-1);
    asr::AsrRequestOptions::Boost grupo;
    grupo.boost = a["boost"].toDouble(2);
    for (const auto& frase : a["phrases"].toString().split('\n', Qt::SkipEmptyParts))
        if (!frase.trimmed().isEmpty()) grupo.phrases.push_back(frase.trimmed().toStdString());
    if (!grupo.phrases.empty()) o.speech_contexts.push_back(std::move(grupo));
    std::shared_ptr<asr::RecognitionStream> fluxo = impl->reconhecedor->streaming_recognize(o, o.language_code);
    fluxo->set_interim_words(true);
    if(recebidos) {
        const auto& opt=fluxo->options();
        *recebidos={{"language_code",QString::fromStdString(opt.language_code)},
                    {"stop_history_eou_ms",opt.stop_history_eou_ms},
                    {"enable_automatic_punctuation",opt.enable_automatic_punctuation},
                    {"enable_word_time_offsets",opt.enable_word_time_offsets},
                    {"enable_speaker_diarization",opt.enable_speaker_diarization}};
        if(!opt.speech_contexts.empty()) {
            (*recebidos)["boost"]=opt.speech_contexts.front().boost;
            (*recebidos)["quantidade"]=int(opt.speech_contexts.front().phrases.size());
        }
    }
    ++impl->abertos;
    return [d=impl, fluxo](const QByteArray& pcm, int hz, bool fim) {
        QJsonArray eventos;
        if (!pcm.isEmpty()) {
            if (pcm.size()%sizeof(float)) throw std::invalid_argument("Bloco PCM inválido.");
            std::vector<float> audio(pcm.size()/sizeof(float));
            std::copy(pcm.cbegin(),pcm.cend(),reinterpret_cast<char*>(audio.data()));
            fluxo->push(audio.data(),audio.size(),hz);
            while (auto r = fluxo->next()) {
                eventos.append(converter(*r));
                if (!r->is_final) break;
            }
        }
        if (fim) eventos.append(converter(fluxo->finish()));
        return eventos;
    };
}
}
