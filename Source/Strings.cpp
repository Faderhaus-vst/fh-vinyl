// FH Vinyl: Wörterbuch Englisch/Deutsch (Schlüssel, Englisch, Deutsch). Anleitung: PB Kit\I18N.md.
#include "PbI18n.h"

const pb::i18n::Table& pb::i18n::pluginStrings()
{
    static const Table table {
        // Parameter (Host)
        { "param.decade",              "Decade",                "Jahrzehnt" },
        { "param.mechanical",          "Mechanical Noise",      "Mechanical Noise" },
        { "param.electrical",          "Electrical Noise",      "Electrical Noise" },
        { "param.hum",                 "Mains Hum",             "Netzbrummen" },
        { "param.dust",                "Dust",                  "Dust" },
        { "param.scratch",             "Scratch",               "Scratch" },
        { "param.warp",                "Warp",                  "Warp" },
        { "param.warpModel",           "Warp Model",            "Warp-Modell" },
        { "param.rpm",                 "RPM",                   "RPM" },
        { "param.spindown",            "Spindown",              "Spindown" },
        { "param.spinTime",            "Spindown Time",         "Spindown-Zeit" },
        { "param.lofi",                "Lo-fi",                 "Lo-fi" },
        { "param.wear",                "Wear",                  "Wear" },
        { "param.input",               "Input",                 "Input" },
        { "param.output",              "Output",                "Output" },

        { "choice.warpModel.bowl",     "Bowl",                  "Schüssel" },
        { "choice.warpModel.saddle",   "Saddle",                "Sattel" },
        { "choice.warpModel.wave",     "Wave",                  "Welle" },

        // Pult
        { "label.time",                "Time",                  "Zeit" },
        { "label.levels",              "LEVELS",                "PEGEL" },
        { "label.decade",              "DECADE",                "JAHRZEHNT" },
        { "label.noise",               "NOISE",                 "RAUSCHEN" },
        { "label.hum",                 "MAINS HUM",             "NETZBRUMMEN" },
        { "label.crackleWarp",         "CRACKLE & WARP",        "KNISTERN & VERFORMUNG" },
        { "label.warpModel",           "WARP MODEL",            "WARP-MODELL" },
        { "label.transport",           "TRANSPORT",             "LAUFWERK" },
        { "label.rpmUnit",             "RPM",                   "U/MIN" },
        { "status.bypass",             "BYPASS ACTIVE · SIGNAL UNPROCESSED", "BYPASS AKTIV · SIGNAL UNBEARBEITET" },
        { "status.stopping",           "RECORD SPINNING DOWN",  "PLATTE LÄUFT AUS" },
        { "status.running",            "PITCH & EFFECTS · VINTAGE", "PITCH & EFFEKTE · VINTAGE" },
        { "tip.spindown",              "Stop: slows the record down to a standstill in the set time; releasing it spins it back up (automatable)",
                                       "Stop: bremst die Platte in der eingestellten Zeit bis zum Stillstand ab, beim Lösen läuft sie wieder an (automatisierbar)" },

        // Werks-Presets und Kategorien (Schlüssel = bisheriger deutscher Name)
        { "Jahrzehnte",                "Decades",               "Jahrzehnte" },
        { "Hauch von Platte",          "Touch of Vinyl",        "Hauch von Platte" },
        { "Neue Pressung",             "Fresh Pressing",        "Neue Pressung" },
        { "Nur Knistern",              "Crackle Only",          "Nur Knistern" },
        { "Siebziger Soul",            "Seventies Soul",        "Siebziger Soul" },
        { "Sechziger Jazz",            "Sixties Jazz",          "Sechziger Jazz" },
        { "Fünfziger Mono",            "Fifties Mono",          "Fünfziger Mono" },
        { "Schellack 78",              "Shellac 78",            "Schellack 78" },
        { "Grammophon",                "Gramophone",            "Grammophon" },
        { "Flohmarkt-Fund",            "Flea Market Find",      "Flohmarkt-Fund" },
        { "Verbogene Platte",          "Warped Record",         "Verbogene Platte" },
        { "Brummender Verstärker",     "Humming Amp",           "Brummender Verstärker" },
        { "Kaputter Tonarm",           "Broken Tonearm",        "Kaputter Tonarm" },
    };
    return table;
}
