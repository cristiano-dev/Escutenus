"""Prepara o SDK e os modelos da revisão aprovada. Uso exclusivo em desenvolvimento."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import tempfile
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
LOCK = json.loads((ROOT / "config/motor.lock.json").read_text())
TOOLS = ROOT / ".tools"
SDK = TOOLS / "sdk"
GGML = "bd4f514db14d87fded667787a7a963bfbaa98e89"


def valido(path, artifact):
    if not path.is_file() or path.stat().st_size != artifact.get("bytes", path.stat().st_size):
        return False
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest() == artifact["sha256"]


def obter(path, artifact, offline):
    if valido(path, artifact):
        return
    if offline:
        raise SystemExit(f"Ausente ou corrompido: {path.name}")
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
        candidate = Path(tmp) / "arquivo"
        urllib.request.urlretrieve(artifact["url"], candidate)
        if not valido(candidate, artifact):
            raise SystemExit(f"Integridade inválida: {path.name}")
        candidate.replace(path)


def executar(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def preparar(args):
    for model in LOCK["models"].values():
        obter(ROOT / "models" / model["file"], model, args.offline)
    archive = TOOLS / "sdk.zip"
    obter(archive, LOCK["sdk"], args.offline)
    with zipfile.ZipFile(archive) as z:
        prefix = "NeMo-Speech.cpp-" + LOCK["sdk"]["revision"] + "/"
        if not SDK.exists():
            z.extractall(TOOLS)
            (TOOLS / prefix).rename(SDK)
        for item in z.infolist():
            if not item.is_dir() and (SDK / item.filename.removeprefix(prefix)).read_bytes() != z.read(item):
                raise SystemExit(f"Fonte do SDK divergente: {item.filename}")
    llama = SDK / "llama.cpp"
    if not (llama / ".git").exists() and not args.offline:
        executar("git", "clone", "--no-checkout", "--filter=blob:none",
                 "https://github.com/ggml-org/llama.cpp.git", llama)
        executar("git", "-C", llama, "checkout", "--detach", GGML)
    if subprocess.check_output(["git", "-C", llama, "rev-parse", "HEAD"], text=True).strip() != GGML:
        raise SystemExit("Revisão incorreta de llama.cpp")
    executar("git", "-C", llama, "diff", "--quiet", "HEAD")
    if os.name != "nt" and not (SDK / ".deps/sentencepiece/lib/libsentencepiece.a").exists():
        if args.offline:
            raise SystemExit("SentencePiece ausente")
        executar("bash", SDK / "scripts/build_sentencepiece_static.sh")
    build = ROOT / "build/nemo"
    executar("cmake", "-S", SDK, "-B", build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
             "-DGGML_NATIVE=ON", "-DGGML_CUDA=" + ("ON" if args.backend == "cuda" else "OFF"),
             "-DGGML_VULKAN=" + ("ON" if args.backend == "vulkan" else "OFF"),
             "-DNEMO_SPEECH_BUILD_CLI=OFF", "-DNEMO_SPEECH_BUILD_TTS=OFF")
    executar("cmake", "--build", build, "--target", "nemo_speech_asr", "-j4")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--offline", action="store_true")
    parser.add_argument("--backend", choices=("cpu", "cuda", "vulkan"), default="cpu")
    preparar(parser.parse_args())
