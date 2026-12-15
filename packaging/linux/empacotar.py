"""Gera um diretório autocontido para a distribuição Linux de compilação."""
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

raiz=Path(__file__).resolve().parents[2]
os.chdir(raiz)
qt=Path(os.environ.get("QT_LIB_DIR",".tools/qt/usr/lib/x86_64-linux-gnu")).resolve()
if not qt.exists():
    qt=Path("/usr/lib/x86_64-linux-gnu")
plugins=Path(os.environ.get("QT_PLUGINS_DIR",qt/"qt6/plugins"))
dist=raiz/"dist"
dist.mkdir(exist_ok=True)
nemo=raiz/"build/nemo/bin"
lock=json.loads(Path("config/motor.lock.json").read_text())
env=dict(os.environ,LD_LIBRARY_PATH=f"{qt}:{nemo}")
nome="Escutenus-0.1.2-linux-x64-cpu"
if re.search(r"GGML_(CUDA|VULKAN):BOOL=ON",Path("build/nemo/CMakeCache.txt").read_text()):
    raise SystemExit("Gere o pacote CPU com o motor CPU.")


def sha(arq):
    with arq.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()


def copiar(arquivo,destino):
    destino.parent.mkdir(parents=True,exist_ok=True)
    shutil.copyfile(arquivo,destino)
    destino.chmod(0o755 if os.access(arquivo,os.X_OK) else 0o644)


with tempfile.TemporaryDirectory(dir=dist) as tmp:
    raiz_pacote=Path(tmp)/nome
    binario=raiz_pacote/"bin"
    licencas=raiz_pacote/"licencas"
    subprocess.run(["cmake","--install","build/release","--component","pacote_linux",
                    "--prefix",str(raiz_pacote)],check=True)
    copiar("packaging/linux/Escutenus",raiz_pacote/"Escutenus")
    (raiz_pacote/"Escutenus").chmod(0o755)
    (binario/"qt.conf").write_text("[Paths]\nPlugins=../plugins\n")
    for categoria in ["platforms","xcbglintegrations","multimedia","imageformats"]:
        for plugin in (plugins/categoria).glob("*.so"):
            copiar(plugin,raiz_pacote/"plugins"/categoria/plugin.name)
    for alvo in [binario/"Escutenus",binario/"escutenus-motor",*(raiz_pacote/"plugins").rglob("*.so")]:
        saida=subprocess.check_output(["ldd",alvo],env=env,text=True)
        for linha in saida.splitlines():
            if "not found" in linha:
                raise RuntimeError(linha)
            m=re.match(r"\s*(lib\S+) => (/\S+) ",linha)
            if not m:
                continue
            lib,origem=m.groups()
            if not lib.startswith(("libQt6","libnemo","libggml","libgomp","libav","libswresample","libswscale","libsentencepiece")):
                continue
            if not (raiz_pacote/"lib"/lib).exists():
                copiar(origem,raiz_pacote/"lib"/lib)
    subprocess.run(["cmake",f"-DPACOTE={raiz_pacote}","-P","packaging/linux/limpar-rpath.cmake"],check=True)
    for alvo in [binario/"Escutenus",binario/"escutenus-motor",*(raiz_pacote/"plugins").rglob("*.so")]:
        ambiente=dict(os.environ,LC_ALL="C")
        ambiente.pop("LD_LIBRARY_PATH",None)
        # Plugins são carregados pelo processo Qt. Os executáveis precisam iniciar sozinhos.
        if alvo.parent!=binario:
            ambiente["LD_LIBRARY_PATH"]=str(raiz_pacote/"lib")
        saida=subprocess.check_output(["ldd",alvo],env=ambiente,text=True)
        if "not found" in saida or str(raiz/".tools") in saida or str(raiz/"build") in saida:
            raise RuntimeError(f"Dependências incompletas em {alvo.name}")
        for linha in saida.splitlines():
            lib,sep,caminho=linha.strip().partition(" => ")
            local=raiz_pacote/"lib"/lib
            if sep and local.is_file() and Path(caminho.rsplit(" (",1)[0]).resolve()!=local.resolve():
                raise RuntimeError(f"{alvo.name} não carregou {lib} do pacote")
    for projeto in ("LICENSE","NOTICE","THIRD_PARTY_NOTICES.md"):
        copiar(Path(".tools/sdk")/projeto,licencas/"nemo"/projeto)
    copiar(".tools/sdk/llama.cpp/LICENSE",licencas/"ggml/LICENSE")
    for f in Path(".tools/sdk/.deps/sentencepiece/share/licenses").rglob("*"):
        if f.is_file():
            copiar(f,licencas/"sentencepiece"/f.name)
    for base in [Path("/usr/share/doc"),Path(".tools/qt/usr/share/doc")]:
        for padrao in ("libqt6*","libavcodec*","libavformat*","libgomp1","libswscale*","libavutil*","libswresample*"):
            for f in base.glob(padrao+"/copyright"):
                copiar(f,licencas/f.parent.name/"copyright")
    for modelo in lock["models"].values():
        f=Path("models")/modelo["file"]
        if sha(f)!=modelo["sha256"] or f.stat().st_size!=modelo["bytes"]:
            raise SystemExit("Peso ausente ou corrompido.")
        copiar(f,binario/f)
    copiar("config/motor.lock.json",raiz_pacote/"motor.lock.json")
    copiar("docs/OPERACAO.md",raiz_pacote/"OPERACAO.md")
    itens=sorted(f for f in raiz_pacote.rglob("*") if f.is_file())
    (raiz_pacote/"SHA256SUMS").write_text("".join(f"{sha(f)}  {f.relative_to(raiz_pacote)}\n" for f in itens))
    pacote=dist/(nome+".tar.gz")
    subprocess.run(["tar","--sort=name","--owner=0","--group=0","--mtime=@0","-C",tmp,"-cf",str(Path(tmp)/"dados.tar"),nome],check=True)
    with (Path(tmp)/"dados.tar.gz").open("wb") as f:
        subprocess.run(["gzip","-1","-n","-c",str(Path(tmp)/"dados.tar")],stdout=f,check=True)
    (Path(tmp)/"dados.tar.gz").replace(pacote)
    (dist/(pacote.name+".sha256")).write_text(sha(pacote)+"  "+pacote.name+"\n")
    print(pacote, pacote.stat().st_size)
