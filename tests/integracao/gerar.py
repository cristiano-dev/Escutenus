"""Material sintético reproduzível, sem captação ou mídia privada."""
import hashlib
import json
from pathlib import Path
import subprocess
import sys
import wave

pasta = Path(sys.argv[1])
pasta.mkdir(parents=True, exist_ok=True)
falas = {
    "A": [("slt","The weather report predicts heavy rain and strong winds across the northern mountains today."),
          ("rms","Tomorrow morning the sun will shine again and temperatures will rise above twenty degrees.")],
    "B": [("rms","The international football championship starts on Monday afternoon at the national stadium."),
          ("slt","Our team has been training for several weeks and the players are ready for the final match."),
          ("rms","Hundreds of fans are buying tickets to support their favorite players in the competition.")]}
canais = []
for nome, lista in falas.items():
    anotacoes = []
    pcm = bytearray()
    for voz, texto in lista:
        dados = subprocess.check_output(["ffmpeg", "-loglevel", "error", "-f", "lavfi", "-i",
                 f"flite=text='{texto}':voice={voz}", "-ar", "16000", "-ac", "1", "-f", "s16le", "-"])
        inicio = len(pcm) // 32
        pcm.extend(dados)
        anotacoes.append([voz,inicio,len(pcm)//32])
        pcm.extend(bytes(32*400))
    pcm.extend(bytes(32*631))
    canais.append(pcm)
    arquivo = pasta / (nome+".wav")
    with wave.open(str(arquivo),"wb") as f:
        f.setparams((1,2,16000,0,"NONE","NONE"))
        f.writeframes(pcm)
    (pasta / (nome+".json")).write_text(json.dumps(anotacoes))
    print(nome,hashlib.sha256(arquivo.read_bytes()).hexdigest(),anotacoes)
with wave.open(str(pasta/"estereo.wav"),"wb") as f:
    f.setparams((2,2,16000,0,"NONE","NONE"))
    misto = bytearray(2*max(map(len,canais)))
    for canal, audio in enumerate(canais):
        for i in (0,1):
            misto[2*canal+i:len(audio)*2:4] = audio[i::2]
    f.writeframes(misto)
