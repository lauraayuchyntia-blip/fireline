// Fireline - localisation: Indonesia, English, Espanol, Portugues, Francais.
// To add a language: add it to Lang + kLangName, then add one column to every row of kText.
#pragma once

enum Lang { L_ID, L_EN, L_ES, L_PT, L_FR, L_COUNT };
static const char* const kLangName[L_COUNT] = {"Indonesia", "English", "Español", "Português", "Français"};
static const char* const kLangCode[L_COUNT] = {"id", "en", "es", "pt", "fr"};

enum Str {
    S_PLAY, S_SKIP, S_TAP, S_LEVEL, S_LEVELUP, S_UP_DMG, S_UP_RATE, S_UP_SPEED, S_UP_HP,
    S_CH1, S_CH1_CLEAR, S_KILLS, S_GAMEOVER, S_RETRY, S_PIPMODE, S_ZZZ, S_MENU, S_NEXT,
    S_INTRO1, S_INTRO2, S_INTRO3, S_INTRO4, S_INTRO5, S_INTRO6,
    S_OUTRO1, S_OUTRO2, S_OUTRO3,
    S_COUNT
};

static const char* const kText[S_COUNT][L_COUNT] = {
    /* S_PLAY    */ {"Main", "Play", "Jugar", "Jogar", "Jouer"},
    /* S_SKIP    */ {"Lewati", "Skip", "Saltar", "Pular", "Passer"},
    /* S_TAP     */ {"Ketuk untuk lanjut", "Tap to continue", "Toca para continuar", "Toque para continuar", "Touchez pour continuer"},
    /* S_LEVEL   */ {"Lv", "Lv", "Nv", "Nv", "Nv"},
    /* S_LEVELUP */ {"Naik level! Pilih satu", "Level up! Pick one", "¡Subes de nivel! Elige uno", "Subiu de nível! Escolha um", "Niveau supérieur ! Choisis"},
    /* S_UP_DMG  */ {"Tembakan Kuat", "Power Shot", "Disparo potente", "Tiro forte", "Tir puissant"},
    /* S_UP_RATE */ {"Tembak Cepat", "Rapid Fire", "Fuego rápido", "Tiro rápido", "Tir rapide"},
    /* S_UP_SPEED*/ {"Kaki Api", "Fire Boots", "Botas de fuego", "Botas de fogo", "Bottes de feu"},
    /* S_UP_HP   */ {"Hati Bara", "Ember Heart", "Corazón ardiente", "Coração em brasa", "Cœur de braise"},
    /* S_CH1     */ {"Bab 1: Gerbang Timur", "Chapter 1: The East Gate", "Capítulo 1: La puerta este", "Capítulo 1: O portão leste", "Chapitre 1 : La porte de l'est"},
    /* S_CH1_CLEAR*/ {"Bab 1 selesai!", "Chapter 1 clear!", "¡Capítulo 1 completado!", "Capítulo 1 concluído!", "Chapitre 1 terminé !"},
    /* S_KILLS   */ {"Musuh", "Foes", "Enemigos", "Inimigos", "Ennemis"},
    /* S_GAMEOVER*/ {"Apimu padam...", "Your flame fades...", "Tu llama se apaga...", "Sua chama se apaga...", "Ta flamme s'éteint..."},
    /* S_RETRY   */ {"Coba lagi", "Retry", "Reintentar", "Tentar de novo", "Réessayer"},
    /* S_PIPMODE */ {"Mode Pip aktif!", "Pip Mode on!", "¡Modo Pip activado!", "Modo Pip ativado!", "Mode Pip activé !"},
    /* S_ZZZ     */ {"Pip ketiduran...", "Pip fell asleep...", "Pip se durmió...", "Pip adormeceu...", "Pip s'est endormi..."},
    /* S_MENU    */ {"Menu", "Menu", "Menú", "Menu", "Menu"},
    /* S_NEXT    */ {"Lanjut", "Continue", "Continuar", "Continuar", "Continuer"},

    /* S_INTRO1  */ {"Seribu tahun lamanya Garis Api menyala di sekeliling Emberhold, kota terakhir, menahan Dusk di luar.",
                     "For a thousand years the Fireline has burned around Emberhold, the last city, holding the Dusk at bay.",
                     "Durante mil años la Fireline ha ardido alrededor de Emberhold, la última ciudad, conteniendo al Dusk.",
                     "Há mil anos a Fireline queima ao redor de Emberhold, a última cidade, contendo o Dusk.",
                     "Depuis mille ans, la Fireline brûle autour d'Emberhold, la dernière cité, et repousse le Dusk."},
    /* S_INTRO2  */ {"Patroli malam lagi. Tiga malam ini apinya terasa... lebih lemah.",
                     "Night patrol again. Third night this week the flame has felt... weaker.",
                     "Otra patrulla nocturna. Es la tercera noche que la llama se siente... más débil.",
                     "Patrulha noturna de novo. Terceira noite que a chama parece... mais fraca.",
                     "Encore une patrouille de nuit. Troisième nuit que la flamme semble... plus faible."},
    /* S_INTRO3  */ {"Rin! Sensorku menjerit! Ada sesuatu menerobos gerbang timur!",
                     "Rin! My sensors are screaming! Something is breaking through the east gate!",
                     "¡Rin! ¡Mis sensores gritan! ¡Algo está atravesando la puerta este!",
                     "Rin! Meus sensores estão gritando! Algo está invadindo o portão leste!",
                     "Rin ! Mes capteurs hurlent ! Quelque chose force la porte de l'est !"},
    /* S_INTRO4  */ {"Kalau begitu, kita sambut. Jangan jauh-jauh, Pip.",
                     "Then let's greet it. Stay close, Pip.",
                     "Entonces vamos a recibirlo. Quédate cerca, Pip.",
                     "Então vamos recebê-lo. Fique perto, Pip.",
                     "Alors allons l'accueillir. Reste près de moi, Pip."},
    /* S_INTRO5  */ {"Selalu! Oh ya, aku bawa camilan. Isinya baterai.",
                     "Always! Also, I packed snacks. They're batteries.",
                     "¡Siempre! Por cierto, traje bocadillos. Son baterías.",
                     "Sempre! Aliás, trouxe lanches. São baterias.",
                     "Toujours ! Au fait, j'ai pris des en-cas. Ce sont des piles."},
    /* S_INTRO6  */ {"Di balik nyala api, Dusk mulai terbangun.",
                     "Beyond the flames, the Dusk was waking up.",
                     "Más allá de las llamas, el Dusk despertaba.",
                     "Além das chamas, o Dusk estava acordando.",
                     "Au-delà des flammes, le Dusk s'éveillait."},
    /* S_OUTRO1  */ {"Itu baru pengintai. Aku membaca ribuan lagi di balik api.",
                     "That was just the scouts. I'm reading thousands more behind the flames.",
                     "Eso solo eran exploradores. Leo miles más detrás de las llamas.",
                     "Eram só os batedores. Detecto milhares atrás das chamas.",
                     "Ce n'étaient que des éclaireurs. J'en capte des milliers derrière les flammes."},
    /* S_OUTRO2  */ {"Maka kita cari tahu siapa yang membuka gerbang itu.",
                     "Then we find out who opened that gate.",
                     "Entonces descubriremos quién abrió esa puerta.",
                     "Então vamos descobrir quem abriu aquele portão.",
                     "Alors on trouve qui a ouvert cette porte."},
    /* S_OUTRO3  */ {"Bersambung di Bab 2: Hutan Abu...",
                     "To be continued in Chapter 2: The Ashen Forest...",
                     "Continuará en el Capítulo 2: El bosque de ceniza...",
                     "Continua no Capítulo 2: A Floresta de Cinzas...",
                     "À suivre au chapitre 2 : La forêt de cendres..."},
};

static int gLangCur = L_EN;
static inline const char* T(Str s) { return kText[s][gLangCur]; }
