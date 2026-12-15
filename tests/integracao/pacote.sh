#!/usr/bin/env bash
# Somente para o pacote Linux produzido por este checkout.
set -euo pipefail
raiz="$PWD"
pasta="$raiz/${1:?informe uma nova pasta em data/testes}"
pacote=Escutenus-0.1.2-linux-x64-cpu
mkdir -p "$pasta"
mkdir "$pasta/extraido" "$pasta/home" "$pasta/comandos"
(cd dist && sha256sum --check "$pacote.tar.gz.sha256")
tar -xzf "dist/$pacote.tar.gz" -C "$pasta/extraido"
instalado="$pasta/extraido/$pacote"
(cd "$instalado" && sha256sum --check SHA256SUMS)
for util in grep dirname; do
    ln -s "$(command -v "$util")" "$pasta/comandos/$util"
done
env -i HOME="$pasta/home" PATH="$pasta/comandos" QT_QPA_PLATFORM=offscreen \
    LANG=C.UTF-8 ESC_SEM_AUDIO_FISICO=1 "$instalado/Escutenus" --verificar
python3 tests/integracao/gerar.py "$pasta/fontes"
# Python atua apenas como controlador externo. O motor usa os arquivos extraídos.
python="$(command -v python3)"
cd "$instalado/bin"
env -i HOME="$pasta/home" PATH="$pasta/comandos" QT_QPA_PLATFORM=offscreen \
    LANG=C.UTF-8 ESC_SEM_AUDIO_FISICO=1 ./Escutenus --verificar
env -i HOME="$pasta/home" PATH="$pasta/comandos" LANG=C.UTF-8 \
    "$python" "$raiz/tests/integracao/cenario_a.py" ./escutenus-motor "$pasta/fontes" "$pasta/a" \
    --contexto 3 --chunk 26 --fifo 32 --cache 128
