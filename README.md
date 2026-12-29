# Simulazione LBM

## 1. Scegli i parametri

Apri **[input/parameters.in](input/parameters.in)**. Modifica soltanto la colonna centrale. Lascia il titolo e le righe nello stesso ordine.

| Parametro | Esercizio 2D | Prova 3D |
|---|---:|---:|
| D | 2 | 3 |
| Q | 9 | 27 |
| N_x | 128 | 32 |
| N_y | 128 | 32 |
| N_z | 1 | 32 |
| tau | 1.0 | 1.0 |
| rho0 | 1.0 | 1.0 |
| U0 | 0.05 | 0.05 |
| n_steps | 10000 | 100 |
| print_every | 100 | 10 |
| paraview_every | 500 | 10 |

Per cambiare modello usa una delle coppie D1Q3, D2Q5, D2Q9, D3Q19 o D3Q27. I passi spaziale e temporale valgono 1 in unità reticolari. Mantieni tau maggiore di 0.5.

## 2. Avvia la simulazione

Dalla cartella in cui si trova il Makefile esegui

```bash
make run
```

La prima volta il comando compila il codice C11. Se cambi solo la tabella, lo stesso comando rilegge i valori senza ricompilare.

| File prodotto | Contenuto |
|---|---|
| `fields_init.in` | Una riga per sito, con densità e componenti della velocità |
| `diagnostics.csv` | Una riga per misura, dal tempo zero al passo finale incluso |
| `tempi.csv` | Una riga di statistiche per run |
| `paraview/campi.pvd` | Indice dei tempi da aprire in ParaView |
| `paraview/campi_*.vti` | Densità e velocità in ogni sito in un singolo istante |

Ogni run locale aggiunge una riga a `tempi.csv` e riscrive i risultati attivi. Per conservare una serie sposta tutta la cartella `paraview` prima della prova successiva. Il file `campi.pvd` elenca solo gli istanti della run appena esportata, anche se rimangono singoli file di una prova precedente.

## 3. Disegna i grafici

Con Python 3, NumPy e Matplotlib esegui

```bash
make plots
```

Ottieni `grafici.pdf` e `grafici.png`. Se sul Mac usi Anaconda puoi dare `make plots PYTHON=/opt/anaconda3/bin/python3`.

## 4. Visualizza il fluido in ParaView

La riga `paraview_every` in [parameters.in](input/parameters.in) stabilisce ogni quanti passi scrivere i campi completi. Con 10 000 passi e intervallo 500 ottieni 21 istanti, da 0 a 10 000. Il passo finale viene incluso anche se cade tra due salvataggi. La riga `print_every` regola indipendentemente le misure di `diagnostics.csv`.

1. Dopo la run, apri **File → Open** in ParaView e seleziona **paraview/campi.pvd**. Lascia i file `.vti` accanto al file `.pvd`.
2. Premi **Apply**. Seleziona **Surface** per il caso 2D. In 3D puoi usare **Slice** per vedere un piano interno.
3. Per il primo grafico scegli **u → Magnitude** nella barra dei colori. All'istante iniziale la densità **rho** è uniforme. Puoi anche scegliere le singole componenti di **u**.
4. Premi **Play** per scorrere gli istanti. Mantieni fissa la scala dei colori per vedere la diminuzione della velocità. Per le frecce usa **Glyph** con **Orientation Array** impostato su **u**.

Su Hydrosoft la cartella si trova in `logs/job_ID/paraview/` se usi `make submit`. Dal terminale del Mac puoi scaricarla con il comando seguente, sostituendo 12345 con il numero del job e adattando il nome del progetto se necessario.

```bash
scp -r hydrosoft:~/fisica_computazionale_new/logs/job_12345/paraview ~/Downloads/paraview_12345
```

Per una prova di prestazioni imposta `paraview_every` a 0. La run salta l'esportazione e lascia intatte le eventuali immagini precedenti. Una vecchia tabella senza questa riga equivale a 0. L'esportazione usa solo funzioni C e POSIX, quindi sul cluster non serve installare ParaView.

## 5. Segui il calcolo nel codice

1. [main.c](source/main.c) mostra l'ordine delle operazioni.
2. [initialization.c](input/initialization.c) legge la tabella, genera i campi e li rilegge in memoria. In 3D ripete il campo iniziale su ogni piano xy con velocità verticale iniziale nulla. In 1D usa solo la velocità lungo x.
3. [simulation.c](source/simulation.c) calcola le popolazioni iniziali. A ogni passo legge da `pop`, scrive in `pop_next`, poi scambia i puntatori.
4. [fields.c](source/fields.c) ricostruisce densità e velocità dalle popolazioni aggiornate.
5. [diagnostic.c](tests/diagnostic.c) misura massa, errore percentuale, energia cinetica, velocità x all'origine e massimo di u_x. [diagnostic.py](tests/diagnostic.py) legge il CSV.
6. [paraview.c](source/paraview.c) scrive un valore di densità e un vettore per sito. In 2D aggiunge una terza componente nulla al vettore. I tempi registrati corrispondono ai passi perché il passo temporale vale 1.

Sul reticolo quadrato il confronto analitico usa il fattore exp(−2νk²t), con ν = (tau − 0.5)/3 e k = 2π/N_x. All'origine u_x parte da zero, quindi per vedere il decadimento guarda il massimo. Per D2Q5 la curva analitica è omessa.

## Test e cluster

- `make test` controlla la geometria e verifica che dai valori di equilibrio si recuperino densità e velocità su tutti e cinque i modelli.
- Su Hydrosoft usa `make submit`. Il job copia i parametri quando parte e scrive i risultati in `logs/job_ID/`. È una versione seriale su CPU.
- `make clean` rimuove solo gli oggetti, le dipendenze e gli eseguibili. Conserva le cartelle e i risultati.

## File da condividere

Il file `.gitignore` esclude eseguibili, file temporanei e risultati. I due file vuoti `.gitkeep` permettono a Git di conservare `build/` e `logs/`. La tabella `input/parameters.in`, i sorgenti e i test rimangono versionabili.

Per vedere anche i file nascosti usa `ls -la`. Su Mac, nel Finder, premi **⌘ + Maiusc + .**.

## Tempi di esecuzione

Alla fine di `make run` leggi il riepilogo nel terminale. Ogni esecuzione completata aggiunge una riga a `tempi.csv`, con i parametri della prova. Su Hydrosoft il riepilogo va nel file `.out` del job e il CSV si trova in `logs/job_ID/tempi.csv`.

| Misura | Intervallo o calcolo |
|---|---|
| `init_s` | Dalla lettura dei parametri alla costruzione delle popolazioni iniziali |
| `evolution_s` | Durata di `time_evolution`, incluse le diagnostiche, il loro CSV e l’eventuale esportazione per ParaView |
| `total_s` | Dall'inizio del main al rilascio della memoria. Esclude compilazione, coda SLURM, grafici e stampa dei tempi |
| `ms_per_step` | 1000 × secondi di evoluzione / numero di passi |
| `steps_per_s` | Numero di passi / secondi di evoluzione |
| `MLUPS` | Numero di siti × passi al secondo / 1 000 000 |

Un aggiornamento di sito comprende tutte le Q popolazioni. Su 128 × 128 siti per 10 000 passi si contano 163 840 000 aggiornamenti. Per confrontare due versioni usa la stessa macchina, gli stessi parametri e lo stesso intervallo fra le diagnostiche. Ripeti la prova più volte perché il carico della macchina può variare.
