"""Dopo make run, eseguire make plots per creare i grafici."""
import matplotlib.pyplot as plt
import numpy as np

# La prima riga del CSV dà il nome a ciascuna colonna.
dati = np.genfromtxt("diagnostics.csv", delimiter=",", names=True)
t = dati["step"]

# Due colonne per leggere insieme massa ed errore, poi le due velocità.
fig, assi = plt.subplots(3, 2, figsize=(12, 11), constrained_layout=True)
fig.suptitle("Evoluzione del fluido", fontsize=18)


def grafico(asse, valori, titolo, riferimento=None):
    """Traccia le misure e, quando disponibile, la curva analitica."""
    asse.plot(t, valori, color="teal", linewidth=2.3, label="Numerica")
    if riferimento is not None and np.isfinite(riferimento).all():
        asse.plot(t, riferimento, "--", color="darkorange", label="Analitica")
        asse.legend()

    asse.set_title(titolo)
    asse.set_xlabel("Passo temporale")
    asse.grid(alpha=0.25)


grafico(assi[0, 0], dati["mass"], "Massa totale")
assi[0, 0].set_ylim(0, 1.1 * max(dati["mass"]))
grafico(assi[0, 1], dati["error_percent"], "Errore relativo sulla massa [%]")

grafico(assi[1, 0], dati["energy"], "Energia cinetica totale")
# La differenza rende visibile una variazione molto piccola della massa.
scarto = dati["mass"] - dati["mass"][0]
grafico(assi[1, 1], scarto, "Scarto dalla massa iniziale")

grafico(assi[2, 0], dati["ux_origin"], "Velocità x all’origine", dati["ux_origin_exact"])
grafico(assi[2, 1], dati["ux_max"], "Massimo della velocità x", dati["ux_max_exact"])

# Salviamo su disco anche quando il cluster non ha un display.
fig.savefig("grafici.pdf")
fig.savefig("grafici.png", dpi=150)
