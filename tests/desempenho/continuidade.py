"""Ensaio F com relógio monotônico, uma fonte sintética e fila limitada."""
import argparse
import array
import base64
import json
import math
from pathlib import Path
import statistics
import subprocess
import threading
import time
import wave

parser=argparse.ArgumentParser()
parser.add_argument("motor")
parser.add_argument("fonte")
parser.add_argument("saida",type=Path)
parser.add_argument("--segundos",type=int,default=120)
parser.add_argument("--contexto",type=int,default=1)
parser.add_argument("--threads",type=int,default=4)
parser.add_argument("--chunk",type=int,default=13)
parser.add_argument("--fifo",type=int,default=80)
parser.add_argument("--cache",type=int,default=264)
args=parser.parse_args()
config={"rnnt_right_context":args.contexto,"threads":args.threads,"chunk":args.chunk,
        "fifo":args.fifo,"spkcache":args.cache}
print(config,flush=True)
args.saida.mkdir(exist_ok=True,parents=True)
p=subprocess.Popen([args.motor,"models",json.dumps(config)],
    stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=(args.saida/"motor.log").open("wb"))
blocos=[]
with wave.open(args.fonte,"rb") as f:
    assert (f.getnchannels(),f.getframerate(),f.getsampwidth())==(1,16000,2)
    while dados:=f.readframes(5120):
        pcm=array.array("f",(x/32768 for x in array.array("h",dados))).tobytes()
        blocos.append((len(dados)/32000,base64.b64encode(pcm).decode()))


def enviar(tipo,s,pcm=""):
    msg={"tipo":tipo,"s":s,"v":1,"id":"ensaio","g":1,"pcm":pcm,"opcoes":{"language_code":"en-US"}}
    p.stdin.write(json.dumps(msg).encode()+b"\n")
    p.stdin.flush()


assert json.loads(p.stdout.readline())["tipo"]=="pronto"
enviar("abrir",0)
assert json.loads(p.stdout.readline())["tipo"]=="aberto"
inicio=time.monotonic()
limite=threading.BoundedSemaphore(10)
tempos={}
falhas=[]
pendencias=0
atrasos=[]
amostras=[]


def coletar():
    try:
        with (args.saida/"transcricao-ensaio.jsonl").open("w",buffering=1) as texto, (args.saida/"medidas.csv").open("w",buffering=1) as metricas:
            metricas.write("seq,segundos,ram,cpu,fila,us,atraso_ms\n")
            for i,linha in enumerate(p.stdout,1):
                evento=json.loads(linha)
                assert evento["s"]==i and evento["g"]==1 and evento["tipo"]=="resultado"
                agora=time.monotonic()-inicio
                atraso=round(1000*(agora-tempos.pop(i)),1)
                atrasos.append(atraso)
                amostras.append((evento["ram"]/1048576,evento["cpu"],evento["fila"]))
                metricas.write(f'{i},{agora:.3f},{evento["ram"]},{evento["cpu"]:.1f},{evento["fila"]},{evento["us"]},{atraso}\n')
                for r in evento["eventos"]:
                    texto.write(json.dumps(dict(r,s=i,g=1,id="ensaio"))+"\n")
                limite.release()
                if evento["fim"]:
                    return
        raise RuntimeError("O motor fechou sem enviar o último resultado")
    except Exception as e:
        falhas.append(e)


thread=threading.Thread(target=coletar)
thread.start()
s=0
alvo=0
try:
    while alvo<args.segundos:
        duracao,pcm=blocos[s%len(blocos)]
        alvo+=duracao
        time.sleep(max(0,inicio+alvo-time.monotonic()))
        if falhas:
            raise falhas[0]
        if not limite.acquire(timeout=0.02):
            pendencias+=1
            if not limite.acquire(timeout=20):
                raise RuntimeError("Sem progresso por 20 s")
        s+=1
        tempos[s]=alvo
        enviar("audio",s,pcm)
    assert limite.acquire(timeout=20)
    tempos[s+1]=alvo
    enviar("fim",s+1)
    thread.join(60)
    assert not thread.is_alive() and not falhas
finally:
    p.stdin.close()
    p.wait(timeout=30)
assert p.returncode==0
ram,cpu,fila=zip(*amostras)
print("duração",round(alvo,3),"s, blocos",s,"esperas por fila cheia",pendencias,"fila máxima",max(fila))
print("RSS MiB em 20%, fim e pico",*[round(v,1) for v in [ram[len(ram)//5],ram[-1],max(ram)]],
      "CPU média por núcleo",round(statistics.mean(cpu),1))
print("resposta desde relógio de entrada em ms, mediana, p95 e máximo",
      statistics.median(atrasos),sorted(atrasos)[math.ceil(len(atrasos)*.95)-1],max(atrasos))
if pendencias:
    raise SystemExit("Perfil sobrecarregado")
