// HOMIES — presets "inspired by"
// Chaque preset est une interprétation de méthodes rendues publiques (interviews
// d'ingénieurs du son, articles) : ce ne sont pas les réglages exacts des disques.
#pragma once

#include <vector>
#include <utility>

namespace homies
{
struct Preset
{
    const char* artist;
    const char* slot;   // "Lead", "Back 1 · Doubles", ...
    std::vector<std::pair<const char*, float>> values;
};

// Valeurs neutres : tout paramètre absent d'un preset reprend ces valeurs
inline const std::vector<std::pair<const char*, float>>& neutralValues()
{
    static const std::vector<std::pair<const char*, float>> v {
        { "tune", 0.0f }, { "speed", 40.0f }, { "shift", 0.0f }, { "formant", 0.0f }, { "shiftmix", 1.0f },
        { "lowcut", 80.0f }, { "mud", 0.0f }, { "presence", 0.0f }, { "air", 0.0f }, { "highcut", 20000.0f },
        { "deess", 0.3f }, { "fet", 0.2f }, { "opto", 0.3f }, { "drive", 0.0f }, { "lofi", 0.0f },
        { "doubler", 0.0f }, { "width", 0.5f }, { "slap", 0.0f }, { "delay", 0.0f }, { "dtime", 3.0f },
        { "feedback", 0.3f }, { "duck", 0.0f }, { "reverb", 0.15f }, { "size", 0.5f }, { "out", 0.0f }
    };
    return v;
}

// dtime : 0 = 1/16, 1 = 1/8, 2 = 1/8 pointée, 3 = 1/4, 4 = 1/4 pointée, 5 = 1/2
inline const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p {
        { "INIT", "Clean", {} },

        // DRAKE — 40 : voix claire et devant, LA-2A très léger, univers sombre et filtré,
        // "filter that hook", lo-fi / sample rate réduit.
        { "DRAKE", "Lead", { {"tune",0.25f},{"speed",80},{"lowcut",90},{"mud",-2},{"presence",1.5f},{"air",1},
                             {"highcut",15000},{"deess",0.4f},{"fet",0.1f},{"opto",0.3f},{"reverb",0.1f},{"size",0.45f},
                             {"delay",0.07f},{"dtime",3},{"feedback",0.25f},{"duck",0.5f} } },
        { "DRAKE", "Back 1 · Doubles", { {"tune",0.3f},{"speed",60},{"lowcut",150},{"mud",-3},{"highcut",7000},{"opto",0.45f},
                             {"doubler",0.5f},{"width",0.8f},{"reverb",0.22f},{"size",0.55f},{"out",-4} } },
        { "DRAKE", "Back 2 · Harmonies", { {"tune",0.4f},{"speed",50},{"lowcut",200},{"mud",-3},{"highcut",4500},{"opto",0.5f},
                             {"lofi",0.25f},{"doubler",0.6f},{"width",1.0f},{"reverb",0.35f},{"size",0.7f},{"out",-6} } },
        { "DRAKE", "Back 3 · Adlibs", { {"lowcut",300},{"highcut",3000},{"fet",0.4f},{"lofi",0.2f},{"width",0.7f},
                             {"delay",0.3f},{"dtime",1},{"feedback",0.4f},{"duck",0.6f},{"reverb",0.25f},{"out",-5} } },

        // JUSTIN BIEBER — Josh Gudwin : creuser le bas-médium pour grossir la voix,
        // pop brillante et tenue, effets en sidechain (duck) pour le mouvement.
        { "JUSTIN BIEBER", "Lead", { {"tune",0.45f},{"speed",35},{"lowcut",100},{"mud",-3},{"presence",2},{"air",3},
                             {"deess",0.55f},{"fet",0.35f},{"opto",0.45f},{"drive",0.08f},{"delay",0.15f},{"dtime",3},
                             {"feedback",0.3f},{"duck",0.8f},{"reverb",0.18f},{"size",0.55f} } },
        { "JUSTIN BIEBER", "Back 1 · Doubles", { {"tune",0.6f},{"speed",25},{"lowcut",140},{"mud",-4},{"presence",1},{"air",4},
                             {"deess",0.6f},{"fet",0.4f},{"opto",0.5f},{"doubler",0.45f},{"width",0.85f},{"reverb",0.2f},{"out",-4} } },
        { "JUSTIN BIEBER", "Back 2 · Harmonies", { {"tune",0.7f},{"speed",20},{"lowcut",180},{"mud",-4},{"air",5},{"deess",0.6f},
                             {"opto",0.55f},{"doubler",0.55f},{"width",1.0f},{"reverb",0.3f},{"size",0.65f},{"duck",0.5f},{"out",-6} } },
        { "JUSTIN BIEBER", "Back 3 · Adlibs", { {"tune",0.5f},{"lowcut",200},{"presence",2},{"air",3},{"fet",0.45f},
                             {"delay",0.35f},{"dtime",2},{"feedback",0.45f},{"duck",0.9f},{"reverb",0.25f},{"width",0.7f},{"out",-5} } },

        // DON TOLIVER — en live : réverbe reprise de l'album, slap court + delay long sur chaque
        // morceau ; voix très accordée, saturée, flottante.
        { "DON TOLIVER", "Lead", { {"tune",1.0f},{"speed",8},{"lowcut",110},{"mud",-2},{"presence",1.5f},{"air",2.5f},
                             {"deess",0.45f},{"fet",0.3f},{"opto",0.4f},{"drive",0.25f},{"slap",0.25f},{"delay",0.2f},
                             {"dtime",3},{"feedback",0.4f},{"duck",0.4f},{"reverb",0.3f},{"size",0.75f} } },
        { "DON TOLIVER", "Back 1 · Doubles", { {"tune",1.0f},{"speed",5},{"lowcut",150},{"mud",-3},{"highcut",11000},{"opto",0.5f},
                             {"drive",0.2f},{"doubler",0.6f},{"width",0.9f},{"reverb",0.4f},{"size",0.8f},{"out",-4} } },
        { "DON TOLIVER", "Back 2 · Harmonies", { {"tune",1.0f},{"speed",5},{"lowcut",200},{"highcut",8000},{"opto",0.5f},
                             {"drive",0.15f},{"doubler",0.6f},{"width",1.0f},{"reverb",0.5f},{"size",0.9f},{"delay",0.15f},{"dtime",4},{"out",-6} } },
        { "DON TOLIVER", "Back 3 · Adlibs", { {"tune",1.0f},{"speed",0},{"lowcut",250},{"highcut",5000},{"drive",0.45f},
                             {"delay",0.45f},{"dtime",4},{"feedback",0.6f},{"duck",0.5f},{"reverb",0.45f},{"size",0.9f},{"width",0.8f},{"out",-5} } },

        // PLAYBOI CARTI — grain / distorsion, autotune dur ; la "baby voice" plus aiguë
        // et la voix grave "alien" passent par la hauteur ET les formants.
        { "PLAYBOI CARTI", "Lead", { {"tune",1.0f},{"speed",0},{"lowcut",120},{"mud",-2},{"presence",3},{"air",2},
                             {"deess",0.4f},{"fet",0.6f},{"opto",0.2f},{"drive",0.45f},{"slap",0.15f},{"reverb",0.08f},{"size",0.35f} } },
        { "PLAYBOI CARTI", "Back 1 · Baby voice", { {"tune",1.0f},{"speed",0},{"shift",4},{"formant",4},{"lowcut",200},{"presence",2},
                             {"fet",0.5f},{"drive",0.35f},{"doubler",0.3f},{"width",0.8f},{"reverb",0.12f},{"out",-3} } },
        { "PLAYBOI CARTI", "Back 2 · Deep alien", { {"tune",1.0f},{"speed",0},{"shift",-5},{"formant",-4},{"lowcut",70},{"mud",-1},
                             {"fet",0.5f},{"drive",0.5f},{"width",0.6f},{"reverb",0.15f},{"out",-3} } },
        { "PLAYBOI CARTI", "Back 3 · Adlibs", { {"tune",1.0f},{"speed",0},{"shift",3},{"formant",2},{"lowcut",350},{"highcut",6000},
                             {"fet",0.7f},{"drive",0.8f},{"delay",0.25f},{"dtime",1},{"feedback",0.35f},{"width",0.9f},{"out",-5} } },

        // OLIVIA DEAN — son soul naturel, prises entières ; en live son ingé dit
        // ne quasiment pas traiter sa voix.
        { "OLIVIA DEAN", "Lead", { {"lowcut",75},{"mud",-1},{"presence",0.5f},{"air",1.5f},{"deess",0.3f},{"fet",0.0f},
                             {"opto",0.25f},{"drive",0.08f},{"reverb",0.15f},{"size",0.45f} } },
        { "OLIVIA DEAN", "Back 1 · Doubles", { {"lowcut",120},{"mud",-2},{"highcut",12000},{"opto",0.35f},{"drive",0.1f},
                             {"doubler",0.3f},{"width",0.75f},{"reverb",0.22f},{"size",0.5f},{"out",-4} } },
        { "OLIVIA DEAN", "Back 2 · Harmonies", { {"lowcut",150},{"mud",-2},{"highcut",9000},{"opto",0.4f},{"drive",0.12f},
                             {"doubler",0.35f},{"width",1.0f},{"reverb",0.3f},{"size",0.6f},{"out",-6} } },
        { "OLIVIA DEAN", "Back 3 · Adlibs", { {"lowcut",180},{"highcut",8000},{"opto",0.3f},{"drive",0.15f},{"slap",0.2f},
                             {"reverb",0.28f},{"width",0.7f},{"out",-6} } },

        // RIHANNA — voix "in your face" et constante (Phil Tan), chaîne de prise
        // C800 > Neve 1081 > Tube-Tech CL-1B (Kuk Harrell) : brillante, très tenue.
        { "RIHANNA", "Lead", { {"tune",0.4f},{"speed",30},{"lowcut",100},{"mud",-2},{"presence",2.5f},{"air",3.5f},
                             {"deess",0.6f},{"fet",0.4f},{"opto",0.55f},{"drive",0.05f},{"delay",0.1f},{"dtime",1},
                             {"duck",0.6f},{"reverb",0.15f},{"size",0.5f} } },
        { "RIHANNA", "Back 1 · Doubles", { {"tune",0.6f},{"speed",20},{"lowcut",140},{"mud",-3},{"presence",1.5f},{"air",4},
                             {"deess",0.6f},{"fet",0.45f},{"opto",0.6f},{"doubler",0.45f},{"width",0.85f},{"reverb",0.2f},{"out",-4} } },
        { "RIHANNA", "Back 2 · Harmonies", { {"tune",0.7f},{"speed",15},{"lowcut",180},{"mud",-3},{"air",5},{"opto",0.6f},
                             {"doubler",0.55f},{"width",1.0f},{"reverb",0.3f},{"size",0.65f},{"out",-6} } },
        { "RIHANNA", "Back 3 · Adlibs", { {"tune",0.5f},{"lowcut",220},{"presence",2.5f},{"air",3},{"fet",0.5f},{"slap",0.2f},
                             {"delay",0.3f},{"dtime",2},{"feedback",0.4f},{"duck",0.7f},{"width",0.7f},{"out",-5} } },

        // A$AP ROCKY — rap devant et sec, compressé ; backs ralentis/graves façon
        // "chopped & screwed" (influence Houston), adlibs filtrées.
        { "ASAP ROCKY", "Lead", { {"tune",0.2f},{"speed",60},{"lowcut",110},{"mud",-3},{"presence",3},{"air",2},
                             {"deess",0.5f},{"fet",0.55f},{"opto",0.3f},{"drive",0.15f},{"slap",0.15f},{"reverb",0.07f},{"size",0.4f} } },
        { "ASAP ROCKY", "Back 1 · Doubles", { {"tune",0.3f},{"lowcut",150},{"mud",-3},{"presence",2},{"fet",0.55f},
                             {"drive",0.15f},{"doubler",0.4f},{"width",0.8f},{"reverb",0.1f},{"out",-4} } },
        { "ASAP ROCKY", "Back 2 · Screwed", { {"shift",-4},{"formant",-2},{"lowcut",70},{"highcut",9000},{"fet",0.4f},
                             {"opto",0.4f},{"drive",0.2f},{"width",0.7f},{"reverb",0.25f},{"size",0.7f},{"out",-4} } },
        { "ASAP ROCKY", "Back 3 · Adlibs", { {"lowcut",400},{"highcut",3500},{"fet",0.6f},{"drive",0.35f},{"delay",0.3f},
                             {"dtime",1},{"feedback",0.35f},{"width",0.8f},{"out",-5} } },

        // KANYE WEST — Auto-Tune assumé (808s & Heartbreak), saturation / distorsion
        // (période Yeezus), bitcrusher (Anthony Kilhoffer sur "In Paris").
        { "KANYE WEST", "Lead", { {"tune",1.0f},{"speed",0},{"lowcut",100},{"mud",-2},{"presence",2.5f},{"air",2},
                             {"deess",0.45f},{"fet",0.5f},{"opto",0.35f},{"drive",0.35f},{"lofi",0.1f},{"delay",0.12f},
                             {"dtime",3},{"reverb",0.2f},{"size",0.7f} } },
        { "KANYE WEST", "Back 1 · 808s robot", { {"tune",1.0f},{"speed",0},{"lowcut",150},{"mud",-3},{"highcut",10000},{"opto",0.5f},
                             {"drive",0.2f},{"doubler",0.5f},{"width",0.9f},{"reverb",0.35f},{"size",0.85f},{"out",-4} } },
        { "KANYE WEST", "Back 2 · Choir", { {"tune",0.6f},{"speed",30},{"lowcut",150},{"mud",-2},{"air",2},{"opto",0.5f},
                             {"doubler",0.7f},{"width",1.0f},{"reverb",0.5f},{"size",0.95f},{"out",-6} } },
        { "KANYE WEST", "Back 3 · Distorted", { {"tune",1.0f},{"speed",0},{"lowcut",250},{"highcut",7000},{"fet",0.7f},
                             {"drive",0.9f},{"lofi",0.35f},{"slap",0.2f},{"width",0.6f},{"reverb",0.15f},{"out",-6} } },

        // MK.GEE — textures lo-fi, voix brumeuse et saturée dans un mix "boueux"
        // assumé, plutôt que la perfection R&B.
        { "MK.GEE", "Lead", { {"tune",0.15f},{"speed",100},{"lowcut",120},{"mud",1},{"presence",1},{"air",-2},{"highcut",9000},
                             {"deess",0.3f},{"opto",0.5f},{"drive",0.35f},{"lofi",0.2f},{"slap",0.2f},{"reverb",0.3f},{"size",0.7f} } },
        { "MK.GEE", "Back 1 · Doubles", { {"lowcut",160},{"highcut",6500},{"opto",0.55f},{"drive",0.3f},{"lofi",0.25f},
                             {"doubler",0.55f},{"width",0.9f},{"reverb",0.4f},{"size",0.8f},{"out",-4} } },
        { "MK.GEE", "Back 2 · Harmonies", { {"lowcut",220},{"highcut",4500},{"opto",0.55f},{"drive",0.25f},{"lofi",0.35f},
                             {"doubler",0.6f},{"width",1.0f},{"reverb",0.55f},{"size",0.9f},{"out",-6} } },
        { "MK.GEE", "Back 3 · Adlibs", { {"lowcut",300},{"highcut",3200},{"drive",0.6f},{"lofi",0.5f},{"delay",0.35f},
                             {"dtime",4},{"feedback",0.55f},{"reverb",0.4f},{"width",0.8f},{"out",-6} } },

        // DIJON — micro en omni, gain "aussi chaud que possible" sans saturer au départ,
        // son de pièce brut et débraillé.
        { "DIJON", "Lead", { {"lowcut",70},{"mud",1},{"presence",1},{"air",0.5f},{"deess",0.25f},{"fet",0.25f},{"opto",0.35f},
                             {"drive",0.4f},{"slap",0.1f},{"reverb",0.28f},{"size",0.35f} } },
        { "DIJON", "Back 1 · Doubles", { {"lowcut",110},{"mud",1},{"highcut",11000},{"opto",0.4f},{"drive",0.45f},
                             {"doubler",0.45f},{"width",0.85f},{"reverb",0.35f},{"size",0.4f},{"out",-4} } },
        { "DIJON", "Back 2 · Gang", { {"lowcut",140},{"highcut",9000},{"fet",0.4f},{"drive",0.55f},{"doubler",0.7f},
                             {"width",1.0f},{"reverb",0.45f},{"size",0.45f},{"out",-5} } },
        { "DIJON", "Back 3 · Adlibs", { {"lowcut",250},{"highcut",5000},{"fet",0.5f},{"drive",0.75f},{"lofi",0.15f},
                             {"slap",0.3f},{"reverb",0.35f},{"width",0.7f},{"out",-6} } },
    };
    return p;
}

} // namespace homies
