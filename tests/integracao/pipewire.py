"""Áudio exclusivamente sintético em servidor de teste, sem monitores de hardware."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time


def testar(pasta):
    ambiente = {**os.environ, "HOME": pasta, "XDG_RUNTIME_DIR": pasta,
                "XDG_CONFIG_HOME": pasta, "XDG_STATE_HOME": pasta,
                "PIPEWIRE_RUNTIME_DIR": pasta, "PIPEWIRE_REMOTE": "pipewire-0",
                "PULSE_SERVER": f"unix:{pasta}/pulse/native"}
    ambiente.pop("ESC_SEM_AUDIO_FISICO", None)
    ambiente.pop("DBUS_SESSION_BUS_ADDRESS", None)
    processos = []

    def iniciar(*cmd, **opcoes):
        p = subprocess.Popen(cmd, env=ambiente, **opcoes)
        processos.append(p)
        return p

    def esperar(nome):
        for _ in range(100):
            if (Path(pasta) / nome).is_socket():
                return
            time.sleep(.03)
        raise RuntimeError("Servidor de teste indisponível")

    def pactl(*cmd):
        return subprocess.check_output(["pactl", "-s", ambiente["PULSE_SERVER"], *cmd],
                                       env=ambiente, timeout=5)

    try:
        iniciar("pipewire")
        esperar("pipewire-0")
        iniciar("wireplumber", "-p", "policy")
        iniciar("pipewire-pulse")
        esperar("pulse/native")
        pactl("load-module", "module-null-sink", "sink_name=esc_teste", "channels=2", "rate=48000")
        for _ in range(40):
            if b"esc_teste.monitor" in pactl("list", "short", "sources"):
                break
            time.sleep(.05)
        else:
            raise RuntimeError("O monitor de teste não apareceu")
        assert not pactl("list", "short", "source-outputs")
        subprocess.run([sys.argv[1], "--listar-entradas"], env=ambiente, check=True, timeout=6)
        assert not pactl("list", "short", "source-outputs")
        # Só o destino virtual privado recebe estes dois níveis de sinal.
        with tempfile.TemporaryFile() as sinal:
            sinal.write(bytes.fromhex("002000c0") * 48000 * 6)
            sinal.seek(0)
            iniciar("paplay", "--raw", "--device=esc_teste", "--format=s16le", "--rate=48000",
                    "--channels=2", stdin=sinal)
            subprocess.run([sys.argv[2]], env=ambiente, check=True, timeout=9)
    finally:
        for p in reversed(processos):
            if p.poll() is None:
                p.terminate()
                try:
                    p.wait(timeout=2)
                except subprocess.TimeoutExpired:
                    p.kill()
                    p.wait()


with tempfile.TemporaryDirectory(prefix="escutenus-pulse-", dir="/tmp") as pasta:
    testar(pasta)
