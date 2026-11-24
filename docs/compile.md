# Compilazione e debug con Docker

Da WSL/Linux, nella root del progetto, con Docker attivo:

```bash
docker build -t lab2 .  # prima volta o dopo modifiche al Dockerfile
docker run --rm --init -it -p 127.0.0.1:5000:5000 -v "$PWD:/workspace" -w /workspace lab2 bash
```

I comandi successivi vanno eseguiti nella shell del container. `make` compila e crea soltanto `msf.out`.

Per il debug:

```bash
make -B && gdbgui --remote --port 5000 --args ./msf.out -t 3 msf/minimo.gr msf/minimo.mp
```

Apri `http://localhost:5000`, scrivi `break main` nella console GDB e premi **Run**. `Ctrl+C` nel terminale arresta gdbgui.

Per Valgrind:

```bash
make -B && valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 ./msf.out -t 3 msf/minimo.gr msf/minimo.mp
```

Entrambi i comandi ricompilano sempre prima di partire; se la compilazione fallisce, si fermano. Cambia `-t 3` e i due percorsi per scegliere thread e file. `exit` chiude il container.
