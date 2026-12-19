"""Controlador de prova. Guarda hipóteses em arquivos privados separados por geração."""
import argparse
import array
import base64
import hashlib
import json
from pathlib import Path
import statistics
import subprocess
import time
import wave

parser = argparse.ArgumentParser()
parser.add_argument("motor")
parser.add_argument("fontes",type=Path)
parser.add_argument("saida",type=Path)
parser.add_argument("--lote",action="store_true")
parser.add_argument("--threads",type=int,default=4)
parser.add_argument("--contexto",type=int,default=1)
parser.add_argument("--chunk",type=int,default=13)
parser.add_argument("--fifo",type=int,default=80)
parser.add_argument("--cache",type=int,default=264)
args = parser.parse_args()
args.saida.mkdir(parents=True,exist_ok=True)
cfg = {"enabled":args.lote, "threads":args.threads,"rnnt_right_context":args.contexto,
       "chunk":args.chunk,"fifo":args.fifo,"spkcache":args.cache}
p = subprocess.Popen([args.motor,"models",json.dumps(cfg)],stdin=subprocess.PIPE,
                     stdout=subprocess.PIPE,stderr=(args.saida/"sdk.log").open("wb"))


def enviar(tipo,n,g,s,**kwargs):
    msg = dict(tipo=tipo,id=n,g=g,s=s,v=1,**kwargs)
    p.stdin.write(json.dumps(msg).encode()+b"\n")
    p.stdin.flush()


def receber():
    r = json.loads(p.stdout.readline())
    assert r["v"]==1 and r["tipo"] not in ("erro","falha","recusado"), r["tipo"]
    return r


def executar(nomes,geracao,parar=False):
    fontes = {n:wave.open(str(args.fontes/(n+".wav"))) for n in nomes}
    resumo = {}
    logs = {}
    inicio = time.monotonic()
    for n in nomes:
        enviar("abrir",n,geracao,0,opcoes={"language_code":"en-US"})
        r = receber()
        assert r["id"]==n and r["tipo"]=="aberto"
        resumo[n] = dict(ram_abertura=r["ram"],ram_pico=0,fluxos=r["motor"]["abertos"],
                         voz_ms=None,finais=0,palavras=0,sem_voz=0,ms=0,tempos=[])
        logs[n] = (args.saida/f"{n}-{geracao}.jsonl").open("w")
    s = 0
    while fontes:
        s += 1
        for n,f in fontes.items():
            dados = array.array("h",f.readframes(5120))
            pcm = array.array("f",(x/32768 for x in dados)).tobytes()
            if n=="A" and parar and s==14:
                enviar("parar",n,geracao,s)
            else:
                enviar("audio" if dados else "fim",n,geracao,s,pcm=base64.b64encode(pcm).decode())
        pendentes = set(fontes)
        while pendentes:
            r = receber()
            n = r["id"]
            pendentes.remove(n)
            assert r["s"]==s and r["g"]==geracao
            info = resumo[n]
            info["ram_pico"] = max(info["ram_pico"],r["ram"])
            if r["tipo"]=="resultado":
                info["ms"] = fontes[n].tell()//16
                info["tempos"].append(r["us"]/1000)
                for e in r["eventos"]:
                    logs[n].write(json.dumps(dict(e,id=n,g=geracao,s=s,entrada=info["ms"]))+"\n")
                    if e["final"]:
                        # No RNNT, a pontuação tardia pertence à fala anterior.
                        temporizadas = "".join(w[0] for w in e["palavras"])
                        assert "".join(e["texto"].split()) == temporizadas, (n, geracao, s)
                    for _,a,b,voz in e["palavras"]:
                        assert 0<=a<=b<=info["ms"] and voz>=0
                        if not e["final"] and voz and not info["voz_ms"]:
                            info["voz_ms"] = info["ms"]
                        if e["final"]:
                            info["palavras"]+=1
                            info["sem_voz"]+=voz==0
                    info["finais"]+=int(e["final"])
            if r.get("fim") or r["tipo"]=="parado":
                fontes.pop(n).close()
                logs[n].close()
                t = info.pop("tempos")
                info.update(s=s,segundos=round(time.monotonic()-inicio,3),
                            mediana_ms=round(statistics.median(t),2),
                            p95_ms=round(sorted(t)[int(.95*len(t))],2))
                info["rtf"]=round(1000*info["segundos"]/info["ms"],3)
                print(geracao,n,info,flush=True)
                if r["tipo"]!="parado":
                    anotado=json.loads((args.fontes/(n+".json")).read_text())
                    assert info["palavras"] and info["finais"] and 0 < (info["voz_ms"] or 0) < anotado[-1][2]
    return resumo


def finais(n,g):
    eventos = [json.loads(x) for x in (args.saida/f"{n}-{g}.jsonl").read_text().splitlines()]
    return [e["palavras"] for e in eventos if e["final"]]


try:
    motor = receber()["motor"]
    assert motor["lote"]==args.lote and motor["asr"]==motor["diar"]==motor["reconhecedores"]==1
    print(cfg,flush=True)
    a = executar("A",1)
    b = executar("B",2)
    par = executar("AB",3)
    manual = executar("AB",4,True)
    assert par["A"]["s"] < par["B"]["s"] and manual["A"]["s"] < manual["B"]["s"]
    assert finais("A",1)==finais("A",3) and finais("B",2)==finais("B",3)==finais("B",4)
    assert finais("A",1)!=finais("B",2)
    print("Referências isoladas idênticas aos fluxos simultâneos, inclusive tempos e vozes.")
finally:
    p.stdin.close()
    p.wait(timeout=30)
assert p.returncode==0
