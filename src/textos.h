// Textos en pantalla. La clave es el texto en espanyol; si falta una traduccion se ensena tal cual.
// Solo letras de Latin-1: son las que dibuja ScriptHookRDR. {} es el hueco para nombres y numeros.
#pragma once
#include <windows.h>
#include <cstring>
#include <map>
#include <string>

inline constexpr int NUM_IDIOMAS = 6;
struct Idioma { const char *id, *nombre; };
inline constexpr Idioma IDIOMAS[NUM_IDIOMAS] = {{"es", "Español"}, {"en", "English"}, {"fr", "Français"}, {"de", "Deutsch"}, {"it", "Italiano"}, {"pt", "Português"}};
inline constexpr const char* TEXTOS[][NUM_IDIOMAS] = {
    // es, en, fr, de, it, pt
    {"Entrando en la partida...", "Joining the game...", "Connexion à la partie...", "Beitritt zum Spiel...", "Accesso alla partita...", "Entrando na partida..."},
    {"Partida creada", "Game created", "Partie créée", "Spiel erstellt", "Partita creata", "Partida criada"},
    {"Conectando con el anfitrión...", "Connecting to the host...", "Connexion à l'hôte...", "Verbindung zum Host...", "Connessione all'host...", "Conectando ao anfitrião..."},
    {"Contraseña de la partida", "Game password", "Mot de passe de la partie", "Passwort des Spiels", "Password della partita", "Senha da partida"},
    {"La partida tiene contraseña", "This game has a password", "Cette partie a un mot de passe", "Dieses Spiel hat ein Passwort", "Questa partita ha una password", "Esta partida tem senha"},
    {"Contraseña incorrecta", "Wrong password", "Mot de passe incorrect", "Falsches Passwort", "Password errata", "Senha incorreta"},
    {"Has salido de la partida", "You have left the game", "Vous avez quitté la partie", "Du hast das Spiel verlassen", "Hai lasciato la partita", "Você saiu da partida"},
    {"La partida está llena", "The game is full", "La partie est complète", "Das Spiel ist voll", "La partita è piena", "A partida está cheia"},
    {"El anfitrión te ha expulsado", "The host has kicked you", "L'hôte vous a expulsé", "Der Host hat dich entfernt", "L'host ti ha espulso", "O anfitrião expulsou você"},
    {"Se ha perdido la conexión", "Connection lost", "Connexion perdue", "Verbindung verloren", "Connessione persa", "Conexão perdida"},
    {"El anfitrión ha cerrado la partida", "The host has closed the game", "L'hôte a fermé la partie", "Der Host hat das Spiel beendet", "L'host ha chiuso la partita", "O anfitrião fechou a partida"},
    {"{} se ha ido", "{} has left", "{} est parti", "{} ist gegangen", "{} se n'è andato", "{} saiu"},
    {"{} se ha unido", "{} has joined", "{} a rejoint la partie", "{} ist beigetreten", "{} si è unito", "{} entrou"},
    {"En solitario", "Playing solo", "En solo", "Allein unterwegs", "In solitaria", "Jogando sozinho"},
    {"En cooperativo", "Playing co-op", "En coopération", "Im Koop", "In cooperativa", "Em cooperativo"},
    {"En una misión", "On a mission", "En mission", "In einer Mission", "In missione", "Em uma missão"},
    {"En una misión, en cooperativo", "On a co-op mission", "En mission en coopération", "In einer Koop-Mission", "In missione cooperativa", "Em uma missão cooperativa"},
    {"Jugando como {}", "Playing as {}", "Joue {}", "Spielt als {}", "Gioca come {}", "Jogando como {}"},
    {"Bajas: {}", "Kills: {}", "Victimes : {}", "Kills: {}", "Uccisioni: {}", "Abates: {}"},
    {"Precisión: {} %", "Accuracy: {}%", "Précision : {} %", "Treffer: {} %", "Precisione: {}%", "Precisão: {}%"},
    {"Conseguir el mod", "Get the mod", "Obtenir le mod", "Mod holen", "Scarica la mod", "Baixar o mod"},
    {"Historia", "Story", "Histoire", "Story", "Storia", "História"},
    {"Tu personaje", "Your character", "Votre personnage", "Deine Figur", "Il tuo personaggio", "Seu personagem"},
    {"elegido", "selected", "choisi", "gewählt", "scelto", "escolhido"},
    {"Otro", "Other", "Autre", "Andere", "Altro", "Outro"},
    {"Este juego no tiene ninguno de la lista.", "This game has none of the characters on the list.", "Ce jeu n'a aucun personnage de la liste.", "Dieses Spiel hat keine Figur aus der Liste.", "Questo gioco non ha nessuno della lista.", "Este jogo não tem nenhum da lista."},
    {"Verme así en mi pantalla", "See it on my screen too", "Me voir ainsi à l'écran", "Auch bei mir anzeigen", "Vedermi così anch'io", "Ver-me assim na minha tela"},
    {"El cambio se hace al cerrar el menú, a pie y fuera de escenas.", "You change when the menu closes, on foot and outside cutscenes.", "Changement à la fermeture du menu, à pied et hors cinématique.", "Wechsel nach dem Schließen des Menüs, zu Fuß, nicht in Szenen.", "Il cambio avviene a menu chiuso, a piedi e fuori dai filmati.", "A troca ocorre ao fechar o menu, a pé e fora de cenas."},
    {"Ese personaje no se puede llevar en tu pantalla", "That character can't be used on your screen", "Ce personnage est impossible à utiliser chez vous", "Diese Figur geht auf deinem Bildschirm nicht", "Quel personaggio non si può usare sul tuo schermo", "Esse personagem não pode ser usado na sua tela"},
    {"El juego se cerró al cambiarte el modelo: lo he desactivado", "The game closed after changing your model: turned off", "Le jeu s'est fermé après le changement : option désactivée", "Das Spiel endete nach dem Figurwechsel: abgeschaltet", "Il gioco si è chiuso dopo il cambio: opzione disattivata", "O jogo fechou após a troca: opção desativada"},
    {"Así te ven los demás. En tu pantalla sigues igual.", "This is how others see you. You look the same to yourself.", "Les autres vous voient ainsi. Rien ne change chez vous.", "So sehen dich die anderen. Bei dir ändert sich nichts.", "Così ti vedono gli altri. Per te non cambia nulla.", "É assim que os outros veem você. Na sua tela nada muda."},
    {"Amos, el capataz", "Amos, the foreman", "Amos, le contremaître", "Amos, der Vorarbeiter", "Amos, il caposquadra", "Amos, o capataz"},
    {"Ayudante del marshal 1", "Marshal's deputy 1", "Adjoint du marshal 1", "Hilfsmarshal 1", "Vice del marshal 1", "Ajudante do marshal 1"},
    {"Ayudante del marshal 2", "Marshal's deputy 2", "Adjoint du marshal 2", "Hilfsmarshal 2", "Vice del marshal 2", "Ajudante do marshal 2"},
    {"Madre superiora", "Mother Superior", "Mère supérieure", "Mutter Oberin", "Madre superiora", "Madre superiora"},
    {"Viejo pistolero", "Aging gunslinger", "Vieux pistolero", "Alter Revolverheld", "Vecchio pistolero", "Velho pistoleiro"},
    {"Marshal de EE. UU.", "US Marshal", "Marshal américain", "US-Marshal", "Marshal degli USA", "Marshal dos EUA"},
    {"Soldado de EE. UU.", "US soldier", "Soldat américain", "US-Soldat", "Soldato degli USA", "Soldado dos EUA"},
    {"Soldado mexicano", "Mexican soldier", "Soldat mexicain", "Mexikanischer Soldat", "Soldato messicano", "Soldado mexicano"},
    {"Zombi", "Zombie", "Zombie", "Zombie", "Zombie", "Zumbi"},
    {"Zombi grande", "Big zombie", "Gros zombie", "Großer Zombie", "Zombie grosso", "Zumbi grande"},
    {"Uncle zombi", "Zombie Uncle", "Uncle zombie", "Zombie-Uncle", "Uncle zombie", "Uncle zumbi"},
    {"Cooperativo", "Co-op", "Coopération", "Koop", "Cooperativa", "Cooperativo"},
    {"Crear partida", "Create game", "Créer une partie", "Spiel erstellen", "Crea partita", "Criar partida"},
    {"Partida de {}", "{}'s game", "Partie de {}", "Spiel von {}", "Partita di {}", "Partida de {}"},
    {"Buscar partidas", "Find games", "Chercher des parties", "Spiele suchen", "Cerca partite", "Buscar partidas"},
    {"Cancelar", "Cancel", "Annuler", "Abbrechen", "Annulla", "Cancelar"},
    {"Creando la partida...", "Creating the game...", "Création de la partie...", "Spiel wird erstellt...", "Creazione della partita...", "Criando a partida..."},
    {"Steam no está disponible. Abre el juego desde Steam.", "Steam is not available. Start the game from Steam.", "Steam n'est pas disponible. Lancez le jeu depuis Steam.", "Steam ist nicht verfügbar. Starte das Spiel über Steam.", "Steam non è disponibile. Avvia il gioco da Steam.", "O Steam não está disponível. Abra o jogo pelo Steam."},
    {"También puedes unirte a un amigo desde Steam o Discord.", "You can also join a friend from Steam or Discord.", "Vous pouvez aussi rejoindre un ami via Steam ou Discord.", "Du kannst auch über Steam oder Discord beitreten.", "Puoi anche unirti a un amico da Steam o Discord.", "Você também pode entrar pelo Steam ou pelo Discord."},
    {"Solo con invitación", "Invite only", "Sur invitation", "Nur auf Einladung", "Solo su invito", "Só com convite"},
    {"Amigos", "Friends", "Amis", "Freunde", "Amici", "Amigos"},
    {"Pública", "Public", "Publique", "Öffentlich", "Pubblica", "Pública"},
    {"Nombre", "Name", "Nom", "Name", "Nome", "Nome"},
    {"Nombre de la partida", "Game name", "Nom de la partie", "Name des Spiels", "Nome della partita", "Nome da partida"},
    {"Quién puede entrar", "Who can join", "Qui peut rejoindre", "Wer beitreten darf", "Chi può entrare", "Quem pode entrar"},
    {"Jugadores", "Players", "Joueurs", "Spieler", "Giocatori", "Jogadores"},
    {"Contraseña", "Password", "Mot de passe", "Passwort", "Password", "Senha"},
    {"Ninguna", "None", "Aucun", "Keins", "Nessuna", "Nenhuma"},
    {"Puesta", "Set", "Défini", "Gesetzt", "Impostata", "Definida"},
    {"Contraseña (vacía = ninguna)", "Password (empty = none)", "Mot de passe (vide = aucun)", "Passwort (leer = keins)", "Password (vuota = nessuna)", "Senha (vazia = nenhuma)"},
    {"Enemigos", "Enemies", "Ennemis", "Gegner", "Nemici", "Inimigos"},
    {"Más con más jugadores", "More with more players", "Plus avec plus de joueurs", "Mehr mit mehr Spielern", "Di più con più giocatori", "Mais com mais jogadores"},
    {"Los normales", "Normal", "Normaux", "Normal", "Normali", "Normais"},
    {"Fuego amigo", "Friendly fire", "Tir allié", "Eigenbeschuss", "Fuoco amico", "Fogo amigo"},
    {"Sí", "On", "Oui", "An", "Sì", "Sim"},
    {"No", "Off", "Non", "Aus", "No", "Não"},
    {"Empezar", "Start", "Commencer", "Starten", "Inizia", "Começar"},
    {"Cualquiera podrá verla en el buscador.", "Anyone can see it in the game list.", "Tout le monde la verra dans la liste.", "Jeder sieht es in der Spielliste.", "Chiunque potrà vederla nella lista.", "Qualquer um poderá vê-la na lista."},
    {"Tus amigos podrán unirse sin invitación.", "Your friends can join without an invite.", "Vos amis pourront rejoindre sans invitation.", "Freunde können ohne Einladung beitreten.", "I tuoi amici potranno entrare senza invito.", "Seus amigos poderão entrar sem convite."},
    {"Solo entra quien tú invites.", "Only people you invite can join.", "Seuls vos invités peuvent rejoindre.", "Nur wen du einlädst, kann beitreten.", "Entra solo chi inviti tu.", "Só entra quem você convidar."},
    {"Buscando...", "Searching...", "Recherche...", "Suche...", "Ricerca...", "Buscando..."},
    {"Actualizar", "Refresh", "Actualiser", "Aktualisieren", "Aggiorna", "Atualizar"},
    {"otra versión", "other version", "autre version", "andere Version", "altra versione", "outra versão"},
    {"con contraseña", "password", "mot de passe", "Passwort", "con password", "com senha"},
    {"No hay partidas públicas ahora mismo. Crea una.", "There are no public games right now. Create one.", "Aucune partie publique pour l'instant. Créez-en une.", "Gerade gibt es keine öffentlichen Spiele. Erstelle eins.", "Nessuna partita pubblica al momento. Creane una.", "Não há partidas públicas agora. Crie uma."},
    {"anfitrión", "host", "hôte", "Host", "host", "anfitrião"},
    {"tú", "you", "vous", "du", "tu", "você"},
    {"Escribir la contraseña", "Enter the password", "Saisir le mot de passe", "Passwort eingeben", "Inserisci la password", "Digitar a senha"},
    {"Ir con el anfitrión", "Go to the host", "Rejoindre l'hôte", "Zum Host gehen", "Vai dall'host", "Ir até o anfitrião"},
    {"Invitar a un amigo", "Invite a friend", "Inviter un ami", "Freund einladen", "Invita un amico", "Convidar um amigo"},
    {"Copiar enlace de invitación", "Copy invite link", "Copier le lien d'invitation", "Einladungslink kopieren", "Copia link d'invito", "Copiar link de convite"},
    {"Cerrar la partida", "Close the game", "Fermer la partie", "Spiel beenden", "Chiudi la partita", "Fechar a partida"},
    {"Salir de la partida", "Leave the game", "Quitter la partie", "Spiel verlassen", "Lascia la partita", "Sair da partida"},
    {"Falta la contraseña.", "The password is missing.", "Il manque le mot de passe.", "Das Passwort fehlt.", "Manca la password.", "Falta a senha."},
    {"El anfitrión está en Undead Nightmare: carga ese modo.", "The host is in Undead Nightmare: load that mode.", "L'hôte est dans Undead Nightmare : chargez ce mode.", "Der Host ist in Undead Nightmare: Lade diesen Modus.", "L'host è in Undead Nightmare: carica quella modalità.", "O anfitrião está em Undead Nightmare: carregue esse modo."},
    {"El anfitrión está en la historia: carga ese modo.", "The host is in the story: load that mode.", "L'hôte est dans l'histoire : chargez ce mode.", "Der Host ist in der Story: Lade diesen Modus.", "L'host è nella storia: carica quella modalità.", "O anfitrião está na história: carregue esse modo."},
    {"{} de {} jugadores", "{} of {} players", "{} joueurs sur {}", "{} von {} Spielern", "{} giocatori su {}", "{} de {} jogadores"},
    {"Expulsar de la partida", "Kick from the game", "Expulser de la partie", "Aus dem Spiel entfernen", "Espelli dalla partita", "Expulsar da partida"},
    {"Volver", "Back", "Retour", "Zurück", "Indietro", "Voltar"},
    {"Abrir la ventana de Steam", "Open the Steam window", "Ouvrir la fenêtre Steam", "Steam-Fenster öffnen", "Apri la finestra di Steam", "Abrir a janela do Steam"},
    {"Invitación enviada a {}", "Invite sent to {}", "Invitation envoyée à {}", "Einladung an {} gesendet", "Invito inviato a {}", "Convite enviado a {}"},
    {"Steam no ha podido enviar la invitación", "Steam could not send the invite", "Steam n'a pas pu envoyer l'invitation", "Steam konnte die Einladung nicht senden", "Steam non ha potuto inviare l'invito", "O Steam não conseguiu enviar o convite"},
    {"invitado", "invited", "invité", "eingeladen", "invitato", "convidado"},
    {"No tienes amigos conectados en Steam.", "You have no friends online on Steam.", "Aucun ami en ligne sur Steam.", "Keine Freunde auf Steam online.", "Nessun amico online su Steam.", "Nenhum amigo online no Steam."},
    {"A quien invites aquí no se le pide contraseña.", "People you invite here need no password.", "Vos invités n'ont pas besoin du mot de passe.", "Wen du hier einlädst, braucht kein Passwort.", "A chi inviti qui non serve la password.", "Quem você convidar aqui não precisa de senha."},
    {"Enlace copiado: pégalo en Discord", "Link copied: paste it in Discord", "Lien copié : collez-le dans Discord", "Link kopiert: in Discord einfügen", "Link copiato: incollalo su Discord", "Link copiado: cole no Discord"},
    {"No se ha podido copiar", "Could not copy", "Copie impossible", "Kopieren nicht möglich", "Impossibile copiare", "Não foi possível copiar"},
    {"Fuego amigo activado", "Friendly fire is on", "Tir allié activé", "Eigenbeschuss ist an", "Fuoco amico attivato", "Fogo amigo ativado"},
    {"Fuego amigo desactivado", "Friendly fire is off", "Tir allié désactivé", "Eigenbeschuss ist aus", "Fuoco amico disattivato", "Fogo amigo desativado"},
    {"En esta partida hay fuego amigo", "This game has friendly fire", "Cette partie a le tir allié", "Hier gilt Eigenbeschuss", "In questa partita c'è fuoco amico", "Esta partida tem fogo amigo"},
    {"Te reúnes con el anfitrión...", "Moving you to the host...", "Vous rejoignez l'hôte...", "Du wirst zum Host gebracht...", "Ti riunisci con l'host...", "Indo até o anfitrião..."},
    {"El anfitrión", "The host", "L'hôte", "Der Host", "L'host", "O anfitrião"},
    {"Has caído. Quien se quede a tu lado te levantará ({} s)", "You are down. Anyone who stays by you will revive you ({} s)", "Vous êtes à terre. Un allié près de vous vous relèvera ({} s)", "Du bist am Boden. Wer bei dir bleibt, hilft dir auf ({} s)", "Sei a terra. Chi ti resta accanto ti rialzerà ({} s)", "Você caiu. Quem ficar ao seu lado vai levantar você ({} s)"},
    {"Levantando a {}...", "Reviving {}...", "Vous relevez {}...", "Du hilfst {} auf...", "Stai rialzando {}...", "Levantando {}..."},
    {"{} ha caído: quédate a su lado y se levantará", "{} is down: stay close to revive them", "{} est à terre : restez à ses côtés pour l'aider", "{} ist am Boden: Bleib in der Nähe, um zu helfen", "{} è a terra: restagli accanto per rialzarlo", "{} caiu: fique ao lado para levantar"},
    {"{} ha muerto: espera a que vuelva", "{} has died: wait for them to return", "{} est mort : attendez son retour", "{} ist gestorben: Warte auf die Rückkehr", "{} è morto: aspetta che torni", "{} morreu: espere voltar"},
    {"{} ha empezado una misión", "{} has started a mission", "{} a commencé une mission", "{} hat eine Mission begonnen", "{} ha iniziato una missione", "{} começou uma missão"},
    {"La misión de {} ha terminado", "{}'s mission is over", "La mission de {} est terminée", "Die Mission von {} ist vorbei", "La missione di {} è finita", "A missão de {} terminou"},
    {"Has empezado una misión de tu partida, no la del anfitrión", "You have started a mission of your own game, not the host's", "Vous avez commencé une mission de votre partie, pas celle de l'hôte", "Du hast eine Mission deines eigenen Spiels begonnen, nicht die des Hosts", "Hai iniziato una missione della tua partita, non quella dell'host", "Você começou uma missão da sua partida, não a do anfitrião"},
    {"Misión del anfitrión", "Host's mission", "Mission de l'hôte", "Mission des Hosts", "Missione dell'host", "Missão do anfitrião"},
    {"En marcha", "In progress", "En cours", "Läuft", "In corso", "Em andamento"},
    {"Ninguna", "None", "Aucune", "Keine", "Nessuna", "Nenhuma"},
    {"{} está viendo una escena", "{} is watching a cutscene", "{} regarde une cinématique", "{} sieht eine Zwischensequenz", "{} sta guardando una scena", "{} está vendo uma cena"},
    {"A: aceptar     B: cancelar     Escribe con el teclado", "A: accept     B: cancel     Type on the keyboard", "A : valider     B : annuler     Tapez au clavier", "A: bestätigen     B: abbrechen     Mit der Tastatur tippen", "A: conferma     B: annulla     Scrivi con la tastiera", "A: aceitar     B: cancelar     Digite no teclado"},
    {"Intro: aceptar     F7: cancelar", "Enter: accept     F7: cancel", "Entrée : valider     F7 : annuler", "Enter: bestätigen     F7: abbrechen", "Invio: conferma     F7: annulla", "Enter: aceitar     F7: cancelar"},
    {"Cruceta: mover     A: elegir     B: volver", "D-pad: move     A: select     B: back", "Croix : bouger     A : choisir     B : retour", "Steuerkreuz: bewegen     A: wählen     B: zurück", "Croce: muovi     A: scegli     B: indietro", "Direcional: mover     A: escolher     B: voltar"},
    {"Clic: elegir     Clic derecho: volver     Rueda: mover", "Click: select     Right click: back     Wheel: move", "Clic : choisir     Clic droit : retour     Molette : bouger", "Klick: wählen     Rechtsklick: zurück     Mausrad: bewegen", "Clic: scegli     Clic destro: indietro     Rotella: muovi", "Clique: escolher     Botão direito: voltar     Roda: mover"},
    {"Flechas: mover     Intro: elegir     Retroceso: volver", "Arrows: move     Enter: select     Backspace: back", "Flèches : bouger     Entrée : choisir     Retour arrière : retour", "Pfeile: bewegen     Enter: wählen     Rücktaste: zurück", "Frecce: muovi     Invio: scegli     Backspace: indietro", "Setas: mover     Enter: escolher     Backspace: voltar"},
    {"Steam no ha podido crear la sala", "Steam could not create the lobby", "Steam n'a pas pu créer le salon", "Steam konnte die Lobby nicht erstellen", "Steam non ha potuto creare la stanza", "O Steam não conseguiu criar a sala"},
    {"La sala está llena", "The lobby is full", "Le salon est complet", "Die Lobby ist voll", "La stanza è piena", "A sala está cheia"},
    {"La sala ya no existe", "The lobby no longer exists", "Le salon n'existe plus", "Die Lobby gibt es nicht mehr", "La stanza non esiste più", "A sala não existe mais"},
    {"Steam no deja entrar en la sala", "Steam won't let you into the lobby", "Steam refuse l'accès au salon", "Steam lässt dich nicht in die Lobby", "Steam non ti fa entrare nella stanza", "O Steam não deixa entrar na sala"},
    {"La sala usa otra versión del mod", "The lobby uses another version of the mod", "Le salon utilise une autre version du mod", "Die Lobby nutzt eine andere Mod-Version", "La stanza usa un'altra versione della mod", "A sala usa outra versão do mod"},
    {"El anfitrión ya no está en la sala", "The host is no longer in the lobby", "L'hôte n'est plus dans le salon", "Der Host ist nicht mehr in der Lobby", "L'host non è più nella stanza", "O anfitrião não está mais na sala"},
    {"Idioma", "Language", "Langue", "Sprache", "Lingua", "Idioma"},
    {"Versión {} instalada: se usará al volver a abrir el juego", "Version {} installed: it starts next time you open the game", "Version {} installée : active au prochain lancement du jeu", "Version {} installiert: aktiv beim nächsten Spielstart", "Versione {} installata: attiva al prossimo avvio del gioco", "Versão {} instalada: vale na próxima vez que abrir o jogo"},
    {"Versión {} instalada: reabre el juego", "Version {} installed: restart the game", "Version {} installée : relancez le jeu", "Version {} installiert: Spiel neu starten", "Versione {} installata: riavvia il gioco", "Versão {} instalada: reabra o jogo"},
    {"Actualizar el mod solo", "Update the mod automatically", "Mise à jour automatique", "Mod automatisch aktualisieren", "Aggiorna il mod da solo", "Atualizar o mod sozinho"},
    {"Hay una versión nueva: {}", "New version available: {}", "Nouvelle version : {}", "Neue Version verfügbar: {}", "Nuova versione: {}", "Nova versão: {}"},
    {"abrir la página", "open the page", "ouvrir la page", "Seite öffnen", "apri la pagina", "abrir a página"},
};
inline int g_idioma = 0;

inline const char* T(const char* es) {
    if (!g_idioma) return es;
    static const auto indice = [] {
        std::map<std::string, int> m;
        for (int i = 0; i < (int)(sizeof TEXTOS / sizeof *TEXTOS); ++i) m[TEXTOS[i][0]] = i;
        return m;
    }();
    auto it = indice.find(es);
    return it == indice.end() ? es : TEXTOS[it->second][g_idioma];
}
inline std::string Txt(const std::string& v) { return v; }
inline std::string Txt(int v) { return std::to_string(v); }
template <class... A>
std::string F(const char* es, const A&... a) {
    std::string s = T(es);
    size_t desde = 0;  // lo ya puesto no se vuelve a mirar: un nombre puede llevar {}
    auto pon = [&](const std::string& v) {
        size_t p = s.find("{}", desde);
        if (p == std::string::npos) return;
        s.replace(p, 2, v);
        desde = p + v.size();
    };
    (pon(Txt(a)), ...);
    return s;
}
// "auto" = el de Windows; si no esta en la lista, ingles
inline int BuscarIdioma(const char* id, LANGID win = GetUserDefaultUILanguage()) {
    for (int i = 0; i < NUM_IDIOMAS; ++i) if (!_stricmp(id, IDIOMAS[i].id)) return i;
    switch (PRIMARYLANGID(win)) {
        case LANG_SPANISH: return 0;
        case LANG_FRENCH: return 2;
        case LANG_GERMAN: return 3;
        case LANG_ITALIAN: return 4;
        case LANG_PORTUGUESE: return 5;
        default: return 1;
    }
}
