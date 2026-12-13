"""Ensaio de vazão em português, com até três fluxos e uma pendência por fluxo."""
import argparse
import array
import base64
import contextlib
import hashlib
import json
from pathlib import Path
import re
import statistics
import subprocess
import time
import wave

# Frases originais de teste. Não há gravações de pessoas neste ensaio.
FRASES = {
    "A": "Hoje o céu está azul e o sol voltou a brilhar na cidade de Salvador.",
    "B": "A biblioteca municipal vai abrir as portas amanhã pela manhã para receber os estudantes.",
    "C": "O time marcou dois gols no segundo tempo e venceu a partida de domingo.",
}


def palavras(texto):
    return re.findall(r"\w+", texto.casefold())


def distancia(a, b):
    linha = list(range(len(b) + 1))
    for i, x in enumerate(a, 1):
        anterior, linha = linha, [i]
        for j, y in enumerate(b, 1):
            linha.append(min(linha[-1] + 1, anterior[j] + 1, anterior[j-1] + (x != y)))
    return linha[-1]


def sintetizar(nome, args):
    original = args.saida / f"{nome}.wav"
    subprocess.run([args.espeak, "-v", "pt-br", "-s", str(args.velocidade), "-w", str(original),
                    FRASES[nome]], check=True)
    fonte = original
    if args.converter:
        fonte = args.saida / f"{nome}-16k.wav"
        subprocess.run(["ffmpeg", "-loglevel", "error", "-nostdin", "-i", str(original),
                        "-ar", "16000", "-c:a", "pcm_s16le", str(fonte)], check=True)
    with wave.open(str(fonte)) as wav:
        assert wav.getsampwidth() == 2 and wav.getnchannels() == 1
        hz = wav.getframerate()
        amostras = array.array("h", wav.readframes(wav.getnframes()))
    amostras.extend([0] * hz)
    blocos = []
    passo = hz * 320 // 1000
    for i in range(0, len(amostras), passo):
        pcm = array.array("f", (x / 32768 for x in amostras[i:i+passo]))
        blocos.append(base64.b64encode(pcm.tobytes()).decode())
    duracao = len(amostras) / hz
    print(nome, "Hz", hz, "áudio com silêncio (s)", round(duracao, 3),
          "SHA-256 do WAV", hashlib.sha256(fonte.read_bytes()).hexdigest())
    return hz, duracao, blocos


def executar(motor, pasta, fontes, referencias, grupo, g):
    def enviar(nome, seq, tipo, **dados):
        msg = dict(id=nome, g=g, v=1, s=seq, tipo=tipo, **dados)
        motor.stdin.write(json.dumps(msg).encode() + b"\n")
        motor.stdin.flush()

    def proximo(nome):
        hz, _, blocos = fontes[nome]
        seq[nome] += 1
        i = seq[nome] - 1
        if i == len(blocos):
            enviar(nome, i+1, "fim")
        else:
            enviar(nome, i+1, "audio", hz=hz, pcm=blocos[i])

    finais = {n: [] for n in grupo}
    seq = dict.fromkeys(grupo, 0)
    ativos = set(grupo)
    memoria, cpu = [], []
    with contextlib.ExitStack() as pilha:
        arquivos = {}
        for n in grupo:
            arquivos[n] = pilha.enter_context((pasta / f"{n}-{g}.jsonl").open("w"))
            enviar(n, 0, "abrir", opcoes={"language_code": "pt-BR"})
            r = json.loads(motor.stdout.readline())
            assert r["tipo"] == "aberto" and r["id"] == n and r["g"] == g
            assert r["efetivos"]["language_code"] == "pt-BR"
        inicio = time.monotonic()
        for n in grupo:
            proximo(n)
        while ativos:
            r = json.loads(motor.stdout.readline())
            n = r["id"]
            assert n in ativos and r["tipo"] == "resultado" and r["g"] == g and r["s"] == seq[n]
            memoria.append(r["ram"])
            cpu.append(r["cpu"])
            for evento in r["eventos"]:
                arquivos[n].write(json.dumps(dict(evento, id=n, g=g, s=seq[n])) + "\n")
                if evento["final"]:
                    finais[n].extend(evento["palavras"])
            if not r["fim"]:
                proximo(n)
                continue
            decorrido = time.monotonic() - inicio
            ativos.remove(n)
            assert seq[n] == len(fontes[n][2]) + 1
            ref = palavras(FRASES[n])
            resultado = palavras(" ".join(w[0] for w in finais[n]))
            erros = distancia(ref, resultado)
            igual = n not in referencias or referencias[n][0] == finais[n]
            referencias.setdefault(n, (finais[n], erros, len(ref)))
            print(grupo, n, "RTF", round(decorrido / fontes[n][1], 3),
                  "palavras", len(resultado), "edições/referência", erros, "/", len(ref),
                  "igual ao isolado" if len(grupo)>1 else "referência", igual, flush=True)
            if not igual:
                raise RuntimeError("Divergência de palavras, tempos ou vozes no canal " + n)
    print(grupo, "RSS pico MiB", round(max(memoria)/1048576, 1),
          "CPU média das amostras (%)", round(statistics.mean(cpu), 1))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("motor")
    parser.add_argument("saida", type=Path)
    parser.add_argument("--espeak", default="espeak-ng")
    parser.add_argument("--velocidade", type=int, default=150)
    parser.add_argument("--converter", action="store_true", help="Converter para 16 kHz antes de enviar")
    parser.add_argument("--contexto", type=int, choices=[0, 1, 3, 6, 13])
    args = parser.parse_args()
    args.saida.mkdir(parents=True)
    fontes = {n: sintetizar(n, args) for n in FRASES}
    referencias = {}
    ajustes = {} if args.contexto is None else {"rnnt_right_context": args.contexto}
    with (args.saida / "motor.log").open("wb") as log, subprocess.Popen(
            [args.motor, "models", json.dumps(ajustes)], stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, stderr=log) as motor:
        pronto = json.loads(motor.stdout.readline())
        assert pronto["tipo"] == "pronto" and pronto["motor"]["reconhecedores"] == 1
        perfil = pronto["motor"]["efetivos"]
        print({k: perfil[k] for k in ("gpu", "threads", "enabled", "rnnt_right_context", "chunk", "fifo", "spkcache")})
        for g, grupo in enumerate(("A", "B", "C", "AB", "ABC"), 1):
            executar(motor, args.saida, fontes, referencias, grupo, g)
    assert motor.returncode == 0
    erros = sum(x[1] for x in referencias.values())
    total = sum(x[2] for x in referencias.values())
    print("WER sintética", erros, "/", total, f"({100*erros/total:.1f}%)")
    vazias = [n for n, (itens, _, _) in referencias.items() if not itens]
    if vazias:
        raise SystemExit("Sem palavras nos fluxos " + ", ".join(vazias))


if __name__ == "__main__":
    main()
