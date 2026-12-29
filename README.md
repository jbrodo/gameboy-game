# Tino il panettiere

Gioco per **Game Boy (DMG-01)** scritto in C con [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020).
La ROM pronta è in [`dist/panettiere.gb`](dist/panettiere.gb).

![Titolo](docs/titolo.png) ![Gioco](docs/gioco.png) ![Forno](docs/forno.png)

## La storia

Tino eredita il forno di nonna Ada, spento da un anno, e il suo ricettario: le pagine sono
tutte bianche. Una ricetta compare solo quando a qualcuno serve davvero. Si comincia dal pane,
poi il libro si apre al capitolo delle torte, fino alla torta della festa che decide se il
forno resta aperto.

| Livello | Cliente | Ricetta | Ordini | Tempo |
|---|---|---|---|---|
| 1 | Berto, pescatore | Pagnotta | 1 | 60 s |
| 2 | Irma, guida alpina | Pane salato | 2 | 60 s |
| 3 | La maestra | Pan brioche | 2 | 55 s |
| 4 | Oreste, 91 anni | Ciambellone | 2 | 50 s |
| 5 | Lia, quasi 7 anni | Torta al cacao | 2 | 50 s |
| 6 | La sindaca | Torta della festa | 3 | 45 s |

Il tempo vale per ogni ordine. Le torte sono più difficili: gli ingredienti vanno messi
nell'ordine della ricetta e si mescola alternando sinistra e destra.

## Comandi

| Tasto | Azione |
|---|---|
| Croce | Muovi Tino |
| A | Prendi, posa, impasta, ferma la cottura |
| B | Butta l'ingrediente in mano |
| START | Pausa |
| SELECT | Musica accesa / spenta |

Ingrediente sbagliato: -5 secondi. Cottura sbagliata o tempo scaduto: perdi un cuore e
ricominci l'ordine. Il livello raggiunto si salva nella cartuccia.

## Musica

Due brani originali in stile jazz francese, scritti per questo gioco:
*Le quattro del mattino* (valzer musette, titolo e storia) e *Pane caldo*
(swing manouche, in cucina).

## Compilare

1. Scarica GBDK-2020 dalle [release](https://github.com/gbdk-2020/gbdk-2020/releases) ed estrailo.
2. Lancia:

```sh
make GBDK_HOME=/percorso/di/gbdk
```

Su Windows usa WSL o MSYS2. Per provare il gioco apri `dist/panettiere.gb` con SameBoy o Emulicious.

## Cartuccia

L'intestazione dichiara MBC5 + RAM + batteria (tipo `0x1B`), ROM da 32 KB, 8 KB di RAM.
Serve quindi una flash cart **MBC5**. Finora il gioco è stato provato solo in emulatore (PyBoy),
non su hardware reale.

## Com'è fatto il codice

| File | Contenuto |
|---|---|
| `src/levels.c` | Livelli: ricetta, tempi, difficoltà, testo del cliente |
| `src/story.c` | Introduzione, regole, finale |
| `src/game.c` | Regole, movimento, collisioni, HUD |
| `src/main.c` | Titolo e sequenza dei livelli |
| `src/gfx.c`, `sound.c`, `save.c` | Schermo e tasti, suoni, salvataggio |
| `src/music.c` | Riproduttore musicale |
| `tools/make_music.py` | Spartiti: genera `src/music_data.c` (`make music`) |
| `tools/make_tiles.py` | Disegni ASCII: genera `src/tiles.c` (`make tiles`) |
| `tools/playtest.py` | Gioca tutta la ROM da solo in emulatore (`make test`) |

**Aggiungere un livello:** nuova voce in `levels[]` in `src/levels.c`. Se serve un prodotto
nuovo, aggiungi il disegno in `make_tiles.py` e il nome nell'`enum` di `src/game.h`, nella stessa
posizione. Limiti: 9 livelli e 128 tile di sfondo (91 già usati).

## Licenza

Copyright (c) 2026 jbrodo. Puoi giocare, studiare, modificare e condividere il gioco, ma **non
venderlo**: codice sotto PolyForm Noncommercial 1.0.0, storia, grafica e musica sotto
CC BY-NC-SA 4.0. Dettagli in [LICENSE.md](LICENSE.md).
