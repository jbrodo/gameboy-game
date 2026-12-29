#include "game.h"

const char *const ingredient_names[] = {
    "FARINA", "ACQUA", "LIEVITO", "SALE",
    "UOVA", "ZUCCHERO", "BURRO", "CACAO"
};

/* Per aggiungere un livello basta una nuova voce qui.
   I pani accettano gli ingredienti in qualsiasi ordine, le torte no. */
const level_t levels[] = {
    {   "PAGNOTTA",
        "BERTO, pescatore\n\n"
        "\"Esco in barca\n"
        "all'alba e torno a\n"
        "sera. Mi basta una\n"
        "pagnotta, ma che\n"
        "sia buona.\"\n\n"
        "Sulla prima pagina\n"
        "affiorano delle\n"
        "parole.",
        PRD_PAGNOTTA, false,
        3, { ING_FARINA, ING_ACQUA, ING_LIEVITO },
        1, 60, 8, 5, 1 },

    {   "PANE SALATO",
        "IRMA, guida alpina\n\n"
        "\"Lassu' il pane\n"
        "sciocco non lo\n"
        "vuole nessuno.\n"
        "Due filoni con il\n"
        "sale, per me e per\n"
        "chi si perde.\"",
        PRD_PANE_SALE, false,
        4, { ING_FARINA, ING_ACQUA, ING_LIEVITO, ING_SALE },
        2, 60, 12, 4, 1 },

    {   "PAN BRIOCHE",
        "LA MAESTRA\n\n"
        "\"Oggi c'e' la gita\n"
        "e meta' classe non\n"
        "ha la merenda.\"\n\n"
        "Dietro di lei,\n"
        "venti facce contro\n"
        "la vetrina.",
        PRD_BRIOCHE, false,
        5, { ING_FARINA, ING_LIEVITO, ING_UOVA, ING_BURRO, ING_ZUCCHERO },
        2, 55, 16, 4, 2 },

    {   "CIAMBELLONE",
        "ORESTE, 91 anni\n\n"
        "\"Ada me lo faceva\n"
        "ogni domenica.\n"
        "Non ricordo la\n"
        "ricetta. Ricordo\n"
        "il profumo.\"\n\n"
        "La pagina si\n"
        "scrive da sola.",
        PRD_CIAMBELLA, true,
        4, { ING_UOVA, ING_ZUCCHERO, ING_BURRO, ING_FARINA },
        2, 50, 16, 3, 2 },

    {   "TORTA CACAO",
        "LIA, quasi 7 anni\n\n"
        "\"Domani e' il mio\n"
        "compleanno, ma il\n"
        "babbo lavora e non\n"
        "sa fare le torte.\n"
        "Ho due euro e un\n"
        "bottone.\"\n\n"
        "Tino sceglie il\n"
        "bottone.",
        PRD_TORTA_CACAO, true,
        5, { ING_BURRO, ING_ZUCCHERO, ING_UOVA, ING_FARINA, ING_CACAO },
        2, 50, 20, 3, 2 },

    {   "TORTA FESTA",
        "LA SINDACA\n\n"
        "\"Stasera c'e' la\n"
        "festa del paese.\n"
        "Se il forno sa\n"
        "fare la torta di\n"
        "Ada, resta aperto.\n"
        "Altrimenti...\"\n\n"
        "Tre piani. Sei\n"
        "ingredienti.\n"
        "Respira, Tino.",
        PRD_TORTA_FESTA, true,
        6, { ING_UOVA, ING_ZUCCHERO, ING_BURRO, ING_FARINA, ING_LIEVITO, ING_CACAO },
        3, 45, 24, 2, 2 },
};

const uint8_t level_count = sizeof(levels) / sizeof(levels[0]);
