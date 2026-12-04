# MBStudio91 IlProfeta

Sintetizzatore polifonico in stile MBStudio91 per Mac, Windows e Linux (VST3, AU su Mac, app autonoma). Segue lo schema del polifonico a cinque voci del 1978: due oscillatori per voce con sync, mixer con rumore, filtro passa basso a 4 poli, due inviluppi ADSR, Poly-Mod, LFO e Wheel-Mod. Il motore è scritto da zero e non usa campioni né codice di altri.

## Scaricare

Le versioni compilate le prepara GitHub a ogni aggiornamento, nella pagina [Releases](../../releases/latest).

| File | Cosa contiene |
|---|---|
| IlProfeta-VST3-mac.zip | plugin VST3 per Mac (Apple Silicon e Intel) |
| IlProfeta-AU-mac.zip | plugin Audio Unit per Mac |
| IlProfeta-App-mac.zip | versione autonoma per Mac |
| IlProfeta-VST3-win.zip | plugin VST3 per Windows 64 bit |
| IlProfeta-App-win.zip | versione autonoma per Windows |
| IlProfeta-VST3-linux.zip / IlProfeta-App-linux.zip | Linux 64 bit |

Su Mac il plugin non è firmato da Apple. Dopo averlo copiato, nel Terminale:

```
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/IlProfeta.vst3 ~/Library/Audio/Plug-Ins/Components/IlProfeta.component /Applications/IlProfeta.app
```

## Il pannello

- **POLY-MOD**: due sorgenti, l'inviluppo del filtro e il VCO B, mandate per ogni voce a frequenza del VCO A, larghezza d'impulso del VCO A e filtro. Con il VCO B sulla frequenza di A nascono suoni metallici e campane.
- **LFO**: frequenza, quantità iniziale e tre forme d'onda (dente di sega, triangolo, quadra) da accendere anche insieme.
- **WHEEL-MOD**: miscela tra LFO e rumore, mandata dalla rotella di modulazione (più la quantità iniziale) a frequenza A e B, larghezza A e B e filtro.
- **VCO A**: frequenza a semitoni (±2 ottave), dente di sega e impulso insieme, larghezza dell'impulso, SYNC sul VCO B.
- **VCO B**: frequenza, intonazione fine, dente di sega, triangolo e impulso, LO FREQ (B diventa un LFO per ogni voce), KBD (spento, B non segue la tastiera).
- **MIXER**: VCO A, VCO B, rumore bianco.
- **FILTRO**: frequenza, risonanza fino all'autooscillazione, quantità d'inviluppo, inseguimento della tastiera (spento, metà, intero). FILTRO A satura di più ed è più morbido in risonanza; FILTRO B è più pulito e perde bassi quando la risonanza sale.
- **INVILUPPO FILTRO** e **INVILUPPO AMP**: ADSR.
- **ESECUZIONE**: quanto la velocity agisce su filtro e volume, escursione del pitch bend (1-12 semitoni), accordatura fine.
- **GENERALE**: glide, VINTAGE (ogni voce un po' stonata e diversa dalle altre, con una lenta deriva), TOLLERANZA (vedi sotto), SPAZIO (voci sparse nello stereo), volume, UNISON (tutte le voci su una nota), RELEASE (spento: le note si chiudono subito), 5 o 10 voci.
- **TOLLERANZA**: simula condensatori e resistenze fuori valore. Ogni voce riceve i suoi difetti quando parte da ferma: la rampa del dente di sega non perfettamente diritta (armonici pari), l'impulso non proprio al 50%, un errore di inseguimento tra i due oscillatori che cambia lungo la tastiera (battimenti diversi in ogni zona). A ogni ciclo aggiunge un sync che scatta con un filo di ritardo variabile e non riporta la fase proprio a zero, un filo di VCO B che passa nella frequenza di A, una piccola instabilità d'intonazione e una perdita tra i canali del mixer. A zero gli oscillatori sono perfetti; il valore di partenza è 3,5.
- 22 suoni di fabbrica originali MBStudio91, più INIT. CARICA e SALVA lavorano con file `.profeta` nella cartella `Documenti/MBStudio91/IlProfeta`.
- **PANIC**: spegne subito tutte le voci.

## Fonti per lo schema

Controllate il 4 dicembre 2026:

- cinque voci, ognuna con due oscillatori, filtro passa basso risonante, amplificatore e due inviluppi; modulazione da LFO e Poly-Mod ([Guitar Center](https://www.guitarcenter.com/Sequential/Prophet-5-5-Voice-Polyphonic-Analog-Synthesizer.gc));
- Poly-Mod con sorgenti inviluppo del filtro e oscillatore B, destinazioni frequenza e larghezza d'impulso dell'oscillatore A e filtro ([Sequential](https://sequential.com/classics-reissued/prophet-5-10/));
- oscillatore A con dente di sega e impulso, B con dente di sega, triangolo e impulso, sync di A su B, modo bassa frequenza e tastiera spenta per B; mixer con A, B e rumore bianco; filtro a 4 poli ([zZounds](https://www.zzounds.com/adid--lp_664_sku_16/item--SEQPROPHET5MOD));
- LFO con dente di sega, triangolo e quadra e una quantità iniziale ([Sweetwater](https://www.sweetwater.com/store/detail/Prophet5)).

Prophet-5 è un marchio di Sequential. IlProfeta non è collegato a Sequential e non ne contiene suoni, programmi o codice.

## Compilare in locale

Serve CMake 3.22 o successivo; JUCE 9.0.5 viene scaricato da solo.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target IlProfeta_VST3 IlProfeta_Standalone
```

`ilprofeta_render` prova il motore senza JUCE (ottoni, sync, campana Poly-Mod, archi, basso, unison, risonanza massima, dieci voci insieme) e controlla livelli e valori non validi. L'icona delle app la genera `Assets/brand/make_icon.py`.

## Licenza

GPL v3. Font del kit MBStudioUI con le rispettive licenze libere nella cartella `MBStudioUI`.
