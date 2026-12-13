"""Um arquivo com o tamanho esperado e hash divergente não pode abrir o motor."""
import json
from pathlib import Path
import subprocess
import sys
import tempfile

manifesto=json.loads(Path(sys.argv[2]).read_text())
with tempfile.TemporaryDirectory() as pasta:
    modelo=manifesto["models"]["asr"]
    alvo=Path(pasta)/modelo["file"]
    for presente in (False,True):
        if presente:
            with alvo.open("wb") as f:
                f.truncate(modelo["bytes"])
        p=subprocess.run([sys.argv[1],pasta],input=b"",capture_output=True,timeout=60)
        resposta=json.loads(p.stdout)
        assert p.returncode!=0 and resposta["tipo"]=="erro" and modelo["file"] in resposta["motivo"]
        assert alvo.exists()==presente
print("Pesos ausentes e adulterados rejeitados antes da inicialização.")
