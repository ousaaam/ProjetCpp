#include "Jeu.h"

#include <algorithm>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <fstream>

#include "Sauvegarde.h"
#include "IconeFenetre.h"

#include "raylib.h"

namespace {

constexpr int LARGEUR = 1100;
constexpr int HAUTEUR = 700;
const char* FICHIER_SAUVEGARDE = "hotel_save.txt";
const char* ENTETE_SAUVEGARDE = "HOTELMANAGER_SAVE 1";

const Color C_FOND = {16, 22, 36, 255};
const Color C_PANEL = {28, 38, 60, 255};
const Color C_PANEL2 = {44, 58, 88, 255};
const Color C_SEL = {58, 78, 120, 255};
const Color C_ACCENT = {255, 196, 61, 255};
const Color C_TEXTE = {235, 238, 245, 255};
const Color C_GRIS = {148, 160, 182, 255};
const Color C_VERT = {88, 205, 125, 255};
const Color C_ROUGE = {238, 90, 90, 255};
const Color C_ORANGE = {245, 150, 60, 255};
const Color C_BLEU = {100, 170, 255, 255};

// ------------------------------------------------------------------ outils
void texte(const std::string& s, int x, int y, int t, Color c) {
    DrawText(s.c_str(), x, y, t, c);
}

void texteCentre(const std::string& s, int cx, int y, int t, Color c) {
    DrawText(s.c_str(), cx - MeasureText(s.c_str(), t) / 2, y, t, c);
}

void texteDroite(const std::string& s, int xDroite, int y, int t, Color c) {
    DrawText(s.c_str(), xDroite - MeasureText(s.c_str(), t), y, t, c);
}

std::string argent(double v) {
    long long n = static_cast<long long>(v >= 0 ? v + 0.5 : v - 0.5);
    return std::to_string(n) + " DH";
}

std::string tronquer(const std::string& s, size_t n) {
    return s.size() <= n ? s : s.substr(0, n - 1) + ".";
}

void panneau(int x, int y, int w, int h, const std::string& titre) {
    DrawRectangle(x, y, w, h, C_PANEL);
    DrawRectangleLines(x, y, w, h, C_PANEL2);
    if (!titre.empty()) {
        DrawRectangle(x, y, w, 30, C_PANEL2);
        texte(titre, x + 12, y + 6, 18, C_ACCENT);
    }
}

void barre(int x, int y, int w, int h, float ratio, Color c) {
    ratio = std::max(0.0f, std::min(1.0f, ratio));
    DrawRectangle(x, y, w, h, Color{12, 16, 26, 255});
    DrawRectangle(x, y, static_cast<int>(w * ratio), h, c);
    DrawRectangleLines(x, y, w, h, C_PANEL2);
}

void ligneSel(int x, int y, int w, int h, bool sel) {
    if (!sel) return;
    DrawRectangle(x, y, w, h, C_SEL);
    DrawRectangleLines(x, y, w, h, C_ACCENT);
}

void aide(const std::string& s) { texte(s, 30, 548, 16, C_GRIS); }

Color couleurType(const std::string& t) {
    if (t == "Simple") return Color{70, 130, 180, 255};
    if (t == "Double") return Color{120, 100, 200, 255};
    return Color{200, 150, 60, 255};
}

Color couleurProprete(int p) {
    if (p >= 70) return C_VERT;
    if (p >= 40) return C_ORANGE;
    return C_ROUGE;
}

bool haut() { return IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP); }
bool bas() { return IsKeyPressed(KEY_S) || IsKeyPressed(KEY_DOWN); }
bool gauche() { return IsKeyPressed(KEY_A) || IsKeyPressed(KEY_LEFT); }
bool droite() { return IsKeyPressed(KEY_D) || IsKeyPressed(KEY_RIGHT); }
bool valider() {
    return IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER) || IsKeyPressed(KEY_SPACE);
}
bool retour() { return IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q); }

// Saisie de texte au clavier (formulaire et recherche)
void saisie(std::string& s, size_t maxLen) {
    int c = GetCharPressed();
    while (c > 0) {
        if (c >= 32 && c <= 126 && s.size() < maxLen) s.push_back(static_cast<char>(c));
        c = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !s.empty()) s.pop_back();
}

}  // namespace

// ============================================================ cycle de vie

Jeu::Jeu()
    : hotel(nullptr), jour(1), ecran(Ecran::MENU), fin(Fin::AUCUNE), quitter(false),
      selection(0), notifOk(true), notifTemps(0.0f), formulaireActif(false), champActif(0),
      rechercheActive(false), etapeResa(0), resaClient(0), resaChambre(0), resaArrivee(1),
      resaNuits(1), resaChamp(0) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    nouvellePartie();
}

Jeu::~Jeu() { delete hotel; }

void Jeu::nouvellePartie() {
    delete hotel;
    hotel = new Hotel();
    jour = 1;
    ecran = Ecran::MENU;
    fin = Fin::AUCUNE;
    selection = 0;
    journal.clear();
    notif.clear();
    notifTemps = 0.0f;
    formulaireActif = false;
    champActif = 0;
    for (std::string& c : champs) c.clear();
    rechercheActive = false;
    recherche.clear();
    etapeResa = 0;
    resaClient = resaChambre = 0;
    resaArrivee = 1;
    resaNuits = 1;
    resaChamp = 0;

    ajouterJournal("Bienvenue, directeur ! Objectif : " + std::to_string(Hotel::OBJECTIF_BUDGET) +
                   " DH et reputation " + std::to_string(Hotel::OBJECTIF_REPUTATION) + " en 30 jours.");
    for (const std::string& m : hotel->accueillirClients()) ajouterJournal(m);
}

void Jeu::executer() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(LARGEUR, HAUTEUR, "Hotel Manager ");
    SetExitKey(KEY_NULL);   // ECHAP sert au retour, pas a quitter
    {
        // Icone de la fenetre : HotelPic.ico (pixels RGBA integres dans IconeFenetre.h).
        Image icone;
        icone.data = const_cast<unsigned char*>(ICONE_PIXELS);
        icone.width = ICONE_LARGEUR;
        icone.height = ICONE_HAUTEUR;
        icone.mipmaps = 1;
        icone.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        SetWindowIcon(icone);   // copie les pixels, pas de UnloadImage
    }
    if (std::ifstream(FICHIER_SAUVEGARDE).good()) {
        notif = "Sauvegarde trouvee : appuyez sur F9 (menu) pour la charger.";
        notifOk = true;
        notifTemps = 6.0f;
    }
    SetTargetFPS(60);
    SetWindowMinSize(LARGEUR / 2, HAUTEUR / 2);

    // Le jeu est dessine dans une texture 1100x700, puis zoomee a la taille de la fenetre.
    RenderTexture2D cible = LoadRenderTexture(LARGEUR, HAUTEUR);
    SetTextureFilter(cible.texture, TEXTURE_FILTER_BILINEAR);
    int ancienneLargeur = LARGEUR, ancienneHauteur = HAUTEUR, ancienX = 0, ancienY = 0;

    while (!WindowShouldClose() && !quitter) {
        // F11 : plein ecran <-> fenetre (ALT+ENTREE marche aussi)
        if (IsKeyPressed(KEY_F11) ||
            (IsKeyPressed(KEY_ENTER) && (IsKeyDown(KEY_LEFT_ALT) || IsKeyDown(KEY_RIGHT_ALT)))) {
            if (IsWindowFullscreen()) {
                ToggleFullscreen();
                SetWindowSize(ancienneLargeur, ancienneHauteur);
                SetWindowPosition(ancienX, ancienY);
            } else {
                ancienneLargeur = GetScreenWidth();
                ancienneHauteur = GetScreenHeight();
                Vector2 pos = GetWindowPosition();
                ancienX = (int)pos.x;
                ancienY = (int)pos.y;
                int moniteur = GetCurrentMonitor();
                SetWindowSize(GetMonitorWidth(moniteur), GetMonitorHeight(moniteur));
                ToggleFullscreen();
            }
        }

        mettreAJour();

        BeginTextureMode(cible);
        ClearBackground(C_FOND);
        dessiner();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(BLACK);
        float ecranL = (float)GetScreenWidth(), ecranH = (float)GetScreenHeight();
        float echelle = std::min(ecranL / LARGEUR, ecranH / HAUTEUR);
        float l = LARGEUR * echelle, h = HAUTEUR * echelle;
        Rectangle source = {0.0f, 0.0f, (float)LARGEUR, -(float)HAUTEUR};   // texture inversee en Y
        Rectangle dest = {(ecranL - l) / 2.0f, (ecranH - h) / 2.0f, l, h};
        DrawTexturePro(cible.texture, source, dest, Vector2{0, 0}, 0.0f, WHITE);
        EndDrawing();
    }
    UnloadRenderTexture(cible);
    CloseWindow();
}

void Jeu::ajouterJournal(const std::string& message) {
    journal.push_back("Jour " + std::to_string(jour) + " : " + message);
    if (journal.size() > 60) journal.erase(journal.begin());
}

void Jeu::notifier(const Resultat& r) {
    notif = r.message;
    notifOk = r.ok;
    notifTemps = 3.5f;
    ajouterJournal(r.message);
}

void Jeu::allerA(Ecran e) {
    ecran = e;
    selection = 0;
    etapeResa = 0;
    formulaireActif = false;
    rechercheActive = false;
    recherche.clear();
}

std::vector<Client*> Jeu::clientsAffiches() const {
    if (recherche.empty()) return hotel->clients;
    return hotel->rechercherClient(recherche);
}

void Jeu::ouvrirMenu(int numero) {
    switch (numero) {
        case 1: allerA(Ecran::CLIENTS); break;
        case 2: allerA(Ecran::CHAMBRES); break;
        case 3: allerA(Ecran::RESERVATIONS); break;
        case 4: allerA(Ecran::FINANCES); break;
        case 5: allerA(Ecran::AMELIORATION); break;
        case 6: allerA(Ecran::REPUTATION); break;
        case 7: allerA(Ecran::STATISTIQUES); break;
        case 8: passerJourSuivant(); break;
        case 9: allerA(Ecran::BILAN); break;
        default: quitter = true; break;
    }
}

void Jeu::sauvegarder() {
    if (ecran == Ecran::FIN) {
        notifier({false, "La partie est terminee : rien a sauvegarder."});
        return;
    }
    std::string tmp = std::string(FICHIER_SAUVEGARDE) + ".tmp";
    {
        std::ofstream out(tmp);
        if (!out) {
            notifier({false, "Impossible d'ecrire le fichier de sauvegarde."});
            return;
        }
        out << ENTETE_SAUVEGARDE << "\n";
        out << "JOUR\t" << jour << "\n";
        for (const std::string& j : journal) out << "J\t" << sauvegarde::nettoyer(j) << "\n";
        for (const std::string& l : hotel->versFichier()) out << l << "\n";
        out << "FIN\n";
        out.flush();
        if (!out) {
            notifier({false, "Erreur pendant la sauvegarde."});
            return;
        }
    }
    std::remove(FICHIER_SAUVEGARDE);
    if (std::rename(tmp.c_str(), FICHIER_SAUVEGARDE) != 0) {
        notifier({false, "Impossible de finaliser la sauvegarde."});
        return;
    }
    notifier({true, "Partie sauvegardee (jour " + std::to_string(jour) + ")."});
}

void Jeu::charger() {
    std::ifstream in(FICHIER_SAUVEGARDE);
    if (!in) {
        notifier({false, "Aucune sauvegarde trouvee."});
        return;
    }
    std::string ligne;
    std::vector<std::string> lignesHotel, nvJournal;
    int nvJour = 0;
    bool fini = false;
    if (!std::getline(in, ligne) || ligne != ENTETE_SAUVEGARDE) {
        notifier({false, "Fichier de sauvegarde invalide."});
        return;
    }
    try {
        while (std::getline(in, ligne)) {
            if (!ligne.empty() && ligne.back() == '\r') ligne.pop_back();
            if (ligne.empty()) continue;
            if (ligne == "FIN") {
                fini = true;
                break;
            }
            sauvegarde::Champs f = sauvegarde::decouper(ligne);
            if (f[0] == "JOUR" && f.size() == 2) nvJour = sauvegarde::entier(f[1]);
            else if (f[0] == "J" && f.size() == 2) nvJournal.push_back(f[1]);
            else lignesHotel.push_back(ligne);
        }
    } catch (const std::exception&) {
        fini = false;
    }
    if (!fini || nvJour < 1 || nvJour > Hotel::DUREE || !hotel->charger(lignesHotel)) {
        notifier({false, "Sauvegarde corrompue : partie actuelle conservee."});
        return;
    }
    jour = nvJour;
    journal = nvJournal;
    fin = Fin::AUCUNE;
    ecran = Ecran::MENU;
    selection = 0;
    formulaireActif = false;
    rechercheActive = false;
    recherche.clear();
    etapeResa = 0;
    notifier({true, "Partie chargee : jour " + std::to_string(jour) + "."});
}

void Jeu::passerJourSuivant() {
    std::vector<std::string> msgs = hotel->finDeJournee(jour);
    for (const std::string& m : msgs) ajouterJournal(m);

    if (hotel->enFaillite()) {
        fin = Fin::FAILLITE;
        ecran = Ecran::FIN;
        return;
    }
    if (jour >= Hotel::DUREE) {
        fin = hotel->objectifsAtteints() ? Fin::VICTOIRE : Fin::OBJECTIFS;
        ecran = Ecran::FIN;
        return;
    }
    jour++;
    for (const std::string& m : hotel->accueillirClients()) ajouterJournal(m);
    notif = "Jour " + std::to_string(jour) + " : solde " + argent(hotel->finance.solde());
    notifOk = true;
    notifTemps = 3.0f;
}

// ============================================================ mise a jour

void Jeu::mettreAJour() {
    if (notifTemps > 0.0f) notifTemps -= GetFrameTime();
    switch (ecran) {
        case Ecran::MENU: majMenu(); break;
        case Ecran::CLIENTS: majClients(); break;
        case Ecran::CHAMBRES: majChambres(); break;
        case Ecran::RESERVATIONS: majReservations(); break;
        case Ecran::FINANCES: majFinances(); break;
        case Ecran::AMELIORATION: majAmelioration(); break;
        case Ecran::REPUTATION:
        case Ecran::STATISTIQUES:
        case Ecran::BILAN: majSimple(); break;
        case Ecran::FIN: majFin(); break;
    }
}

void Jeu::majMenu() {
    const int NB = 12;   // 10 entrees du cahier des charges + Sauvegarder + Charger
    if (IsKeyPressed(KEY_F5)) {
        sauvegarder();
        return;
    }
    if (IsKeyPressed(KEY_F9)) {
        charger();
        return;
    }
    if (haut()) selection = (selection + NB - 1) % NB;
    if (bas()) selection = (selection + 1) % NB;
    for (int n = 0; n <= 9; n++) {
        if (IsKeyPressed(KEY_ZERO + n)) {
            ouvrirMenu(n);
            return;
        }
    }
    if (valider()) {
        if (selection == 10) sauvegarder();
        else if (selection == 11) charger();
        else ouvrirMenu((selection + 1) % 10);
    }
}

void Jeu::majClients() {
    if (formulaireActif) {
        majFormulaireClient();
        return;
    }
    if (rechercheActive) {
        size_t avant = recherche.size();
        saisie(recherche, 20);
        if (recherche.size() != avant) selection = 0;
        if (valider()) rechercheActive = false;
        if (IsKeyPressed(KEY_ESCAPE)) {
            rechercheActive = false;
            recherche.clear();
        }
        return;
    }

    std::vector<Client*> liste = clientsAffiches();
    int n = static_cast<int>(liste.size());
    if (n > 0) {
        if (haut()) selection = (selection + n - 1) % n;
        if (bas()) selection = (selection + 1) % n;
    }
    if (selection >= n) selection = n > 0 ? n - 1 : 0;

    if (IsKeyPressed(KEY_N)) {
        formulaireActif = true;
        champActif = 0;
        for (std::string& c : champs) c.clear();
        return;
    }
    if (IsKeyPressed(KEY_F)) {
        rechercheActive = true;
        return;
    }
    if (IsKeyPressed(KEY_X) && n > 0) {
        notifier(hotel->supprimerClient(liste[selection]->id, jour));
        return;
    }
    if (retour()) {
        if (!recherche.empty()) recherche.clear();
        else allerA(Ecran::MENU);
    }
}

void Jeu::majFormulaireClient() {
    saisie(champs[champActif], champActif >= 2 ? 15 : 20);
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_TAB)) champActif = (champActif + 1) % 4;
    if (IsKeyPressed(KEY_UP)) champActif = (champActif + 3) % 4;
    if (IsKeyPressed(KEY_ESCAPE)) {
        formulaireActif = false;
        return;
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        if (champActif < 3) {
            champActif++;
        } else {
            bool complet = true;
            for (const std::string& c : champs)
                if (c.empty()) complet = false;
            if (!complet) {
                notifier({false, "Tous les champs du formulaire sont obligatoires."});
            } else {
                Resultat r = hotel->ajouterClient(champs[0], champs[1], champs[2], champs[3]);
                notifier(r);
                if (r.ok) formulaireActif = false;
            }
        }
    }
}

void Jeu::majChambres() {
    const std::vector<Chambre*>& chs = hotel->chambres;
    int n = static_cast<int>(chs.size());
    if (selection >= n) selection = n - 1;
    const int cols = 4;
    if (gauche() && selection % cols > 0) selection--;
    if (droite() && selection % cols < cols - 1 && selection + 1 < n) selection++;
    if (haut() && selection - cols >= 0) selection -= cols;
    if (bas() && selection + cols < n) selection += cols;
    if (valider()) notifier(hotel->nettoyerChambre(chs[selection], jour));
    if (retour()) allerA(Ecran::MENU);
}

void Jeu::majReservations() {
    if (etapeResa == 0) {
        std::vector<Reservation*> liste = hotel->reservationsEnCours(jour);
        int n = static_cast<int>(liste.size());
        if (selection >= n) selection = n > 0 ? n - 1 : 0;
        if (n > 0) {
            if (haut()) selection = (selection + n - 1) % n;
            if (bas()) selection = (selection + 1) % n;
        }
        if (IsKeyPressed(KEY_N)) {
            if (hotel->clients.empty()) {
                notifier({false, "Aucun client : ajoutez-en un d'abord (menu 1)."});
            } else {
                etapeResa = 1;
                resaClient = 0;
            }
            return;
        }
        if (n > 0 && IsKeyPressed(KEY_P)) {
            notifier(hotel->encaisser(liste[selection]->id, jour));
            return;
        }
        if (n > 0 && IsKeyPressed(KEY_X)) {
            notifier(hotel->annulerReservation(liste[selection]->id, jour));
            return;
        }
        if (retour()) allerA(Ecran::MENU);
        return;
    }

    const std::vector<Client*>& clients = hotel->clients;
    const std::vector<Chambre*>& chambres = hotel->chambres;

    if (etapeResa == 1) {
        int n = static_cast<int>(clients.size());
        if (n == 0) {
            etapeResa = 0;
            return;
        }
        if (resaClient >= n) resaClient = n - 1;
        if (haut()) resaClient = (resaClient + n - 1) % n;
        if (bas()) resaClient = (resaClient + 1) % n;
        if (valider()) {
            etapeResa = 2;
            resaChambre = 0;
        } else if (retour()) {
            etapeResa = 0;
        }
    } else if (etapeResa == 2) {
        int n = static_cast<int>(chambres.size());
        if (haut()) resaChambre = (resaChambre + n - 1) % n;
        if (bas()) resaChambre = (resaChambre + 1) % n;
        if (valider()) {
            etapeResa = 3;
            resaArrivee = jour;
            resaNuits = std::max(1, std::min(7, clients[resaClient]->nuitsSouhaitees));
            resaChamp = 0;
        } else if (retour()) {
            etapeResa = 1;
        }
    } else if (etapeResa == 3) {
        if (haut() || bas()) resaChamp = 1 - resaChamp;
        int delta = 0;
        if (gauche()) delta = -1;
        if (droite()) delta = 1;
        if (delta != 0) {
            if (resaChamp == 0) resaArrivee += delta;
            else resaNuits += delta;
        }
        resaArrivee = std::max(jour, std::min(Hotel::DUREE, resaArrivee));
        int maxNuits = std::max(1, std::min(7, Hotel::DUREE + 1 - resaArrivee));
        resaNuits = std::max(1, std::min(maxNuits, resaNuits));

        if (valider()) {
            Resultat r = hotel->creerReservation(clients[resaClient], chambres[resaChambre],
                                                 resaArrivee, resaNuits, jour);
            notifier(r);
            if (r.ok) {
                etapeResa = 0;
                selection = 0;
            }
        } else if (retour()) {
            etapeResa = 2;
        }
    }
}

void Jeu::majFinances() {
    const int n = 4;
    if (haut()) selection = (selection + n - 1) % n;
    if (bas()) selection = (selection + 1) % n;
    if (valider()) notifier(hotel->depenseManuelle(selection, jour));
    if (retour()) allerA(Ecran::MENU);
}

void Jeu::majAmelioration() {
    const int n = 4;
    if (haut()) selection = (selection + n - 1) % n;
    if (bas()) selection = (selection + 1) % n;
    if (valider()) notifier(hotel->ameliorer(selection, jour));
    if (retour()) allerA(Ecran::MENU);
}

void Jeu::majSimple() {
    if (retour() || valider()) allerA(Ecran::MENU);
}

void Jeu::majFin() {
    if (IsKeyPressed(KEY_R) || valider()) {
        nouvellePartie();
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_Q)) quitter = true;
}

// ============================================================== affichage

void Jeu::dessiner() {
    dessinerEntete();
    switch (ecran) {
        case Ecran::MENU: dessinerMenu(); break;
        case Ecran::CLIENTS: dessinerClients(); break;
        case Ecran::CHAMBRES: dessinerChambres(); break;
        case Ecran::RESERVATIONS: dessinerReservations(); break;
        case Ecran::FINANCES: dessinerFinances(); break;
        case Ecran::AMELIORATION: dessinerAmelioration(); break;
        case Ecran::REPUTATION: dessinerReputation(); break;
        case Ecran::STATISTIQUES: dessinerStatistiques(); break;
        case Ecran::BILAN: dessinerBilan(); break;
        case Ecran::FIN: dessinerFin(); break;
    }
    dessinerPied();
    if (ecran == Ecran::CLIENTS && formulaireActif) dessinerFormulaire();
}

void Jeu::dessinerEntete() {
    DrawRectangle(0, 0, LARGEUR, 72, C_PANEL);
    DrawRectangle(0, 70, LARGEUR, 2, C_ACCENT);
    texte("HOTEL MANAGER", 20, 12, 30, C_ACCENT);
    texte("WASD pour naviguer", 20, 48, 14, C_GRIS);

    texte("JOUR", 320, 8, 14, C_GRIS);
    texte(std::to_string(jour) + " / " + std::to_string(Hotel::DUREE), 320, 26, 24, C_TEXTE);
    barre(320, 56, 120, 8, static_cast<float>(jour) / Hotel::DUREE, C_BLEU);

    double solde = hotel->finance.solde();
    texte("BUDGET", 480, 8, 14, C_GRIS);
    texte(argent(solde), 480, 26, 24, solde < 0 ? C_ROUGE : C_VERT);

    int rep = hotel->reputation;
    texte("REPUTATION", 690, 8, 14, C_GRIS);
    texte(std::to_string(rep) + " / 100", 690, 26, 24, C_TEXTE);
    barre(690, 56, 150, 8, rep / 100.0f, couleurProprete(rep));

    texte("NIVEAU", 890, 8, 14, C_GRIS);
    texte(std::to_string(hotel->niveau), 890, 26, 24, C_TEXTE);
    texte("CLIENTS", 970, 8, 14, C_GRIS);
    texte(std::to_string(hotel->clients.size()), 970, 26, 24, C_TEXTE);
}

void Jeu::dessinerPied() {
    if (notifTemps > 0.0f) {
        Color fond = notifOk ? Color{30, 90, 60, 255} : Color{120, 40, 40, 255};
        DrawRectangle(30, 574, 1040, 30, fond);
        DrawRectangleLines(30, 574, 1040, 30, C_TEXTE);
        texte(tronquer(notif, 110), 42, 580, 18, C_TEXTE);
    }
    panneau(30, 612, 1040, 78, "");
    int n = static_cast<int>(journal.size());
    for (int i = 0; i < 3 && i < n; i++) {
        const std::string& m = journal[n - 1 - i];
        texte(tronquer(m, 120), 42, 618 + (2 - std::min(2, n - 1 - i) - (2 - std::min(2, n - 1))) * 0 + (std::min(2, n - 1) - i) * 22, 16,
              i == 0 ? C_TEXTE : C_GRIS);
    }
}

// ------------------------------------------------------------------- menu

void Jeu::dessinerMenu() {
    panneau(30, 84, 420, 452, "MENU PRINCIPAL");
    static const char* items[12] = {
        "1. Gestion des clients",      "2. Gestion des chambres",
        "3. Gestion des reservations", "4. Gestion des finances",
        "5. Amelioration de l'hotel",  "6. Consulter la reputation",
        "7. Consulter les statistiques", "8. Passer au jour suivant",
        "9. Afficher le bilan",        "0. Quitter le jeu",
        "F5. Sauvegarder la partie",   "F9. Charger la sauvegarde"};
    for (int i = 0; i < 12; i++) {
        int y = 122 + i * 33 + (i >= 10 ? 6 : 0);
        bool sel = i == selection;
        ligneSel(40, y, 400, 30, sel);
        texte(items[i], 56, y + 5, 20, sel ? C_ACCENT : (i >= 10 ? C_VERT : C_TEXTE));
    }

    panneau(470, 84, 600, 452, "APERCU DE L'HOTEL");
    const std::vector<Chambre*>& chs = hotel->chambres;
    for (size_t i = 0; i < chs.size(); i++) {
        int col = static_cast<int>(i) % 4, row = static_cast<int>(i) / 4;
        int x = 486 + col * 144, y = 126 + row * 100;
        Chambre* ch = chs[i];
        DrawRectangle(x, y, 134, 90, couleurType(ch->type()));
        DrawRectangleLines(x, y, 134, 90, C_TEXTE);
        texte("Chambre " + std::to_string(ch->numero), x + 8, y + 8, 18, WHITE);
        texte(ch->type(), x + 8, y + 32, 16, WHITE);
        bool occ = hotel->estOccupee(ch, jour);
        DrawRectangle(x + 8, y + 58, 118, 24, occ ? C_ROUGE : C_VERT);
        texteCentre(occ ? "OCCUPEE" : "LIBRE", x + 67, y + 62, 16, C_FOND);
    }

    double solde = hotel->finance.solde();
    texte("OBJECTIFS (a atteindre au jour 30)", 486, 340, 18, C_ACCENT);
    texte("Budget : " + argent(solde) + " / " + std::to_string(Hotel::OBJECTIF_BUDGET) + " DH", 486,
          368, 16, C_TEXTE);
    barre(486, 388, 560, 16, static_cast<float>(solde / Hotel::OBJECTIF_BUDGET),
          solde >= Hotel::OBJECTIF_BUDGET ? C_VERT : C_BLEU);
    texte("Reputation : " + std::to_string(hotel->reputation) + " / " +
              std::to_string(Hotel::OBJECTIF_REPUTATION),
          486, 414, 16, C_TEXTE);
    barre(486, 434, 560, 16, static_cast<float>(hotel->reputation) / Hotel::OBJECTIF_REPUTATION,
          hotel->reputation >= Hotel::OBJECTIF_REPUTATION ? C_VERT : C_BLEU);
    texte("Charges fixes : " + argent(hotel->chargesQuotidiennes()) + " par jour", 486, 464, 16,
          C_ORANGE);
    texte("Occupation aujourd'hui : " + std::to_string(hotel->nbChambresOccupees(jour)) + " / " +
              std::to_string(chs.size()),
          486, 490, 16, C_TEXTE);
    aide("W/S : choisir   ENTREE : ouvrir   numero (0-9)   F5 : sauvegarder   F9 : charger");
}

// ----------------------------------------------------------------- clients

void Jeu::dessinerClients() {
    std::vector<Client*> liste = clientsAffiches();
    int n = static_cast<int>(liste.size());
    bool blink = (static_cast<int>(GetTime() * 2) % 2) == 0;
    std::string titre = "CLIENTS (" + std::to_string(n) + ")";
    if (rechercheActive || !recherche.empty())
        titre += "   recherche : " + recherche + (rechercheActive && blink ? "_" : "");
    panneau(30, 84, 640, 452, titre);

    texte("ID", 44, 122, 14, C_GRIS);
    texte("NOM", 80, 122, 14, C_GRIS);
    texte("TELEPHONE", 300, 122, 14, C_GRIS);
    texte("SOUHAIT", 410, 122, 14, C_GRIS);
    texte("ETAT", 550, 122, 14, C_GRIS);

    int offset = selection >= 12 ? selection - 11 : 0;
    for (int i = 0; i < 12 && offset + i < n; i++) {
        Client* c = liste[offset + i];
        int y = 142 + i * 31;
        ligneSel(38, y, 624, 28, offset + i == selection);
        texte(std::to_string(c->id), 44, y + 6, 16, C_GRIS);
        texte(tronquer(c->nomComplet(), 22), 80, y + 6, 16, C_TEXTE);
        texte(c->telephone, 300, y + 6, 16, C_TEXTE);
        texte(c->typeSouhaite + " " + std::to_string(c->nuitsSouhaitees) + "n", 410, y + 6, 16,
              C_BLEU);
        if (hotel->clientAReservation(c->id, jour))
            texte("Reserve", 550, y + 6, 16, C_VERT);
        else
            texte("Attente " + std::to_string(c->joursAttente) + "j", 550, y + 6, 16,
                  c->joursAttente >= 2 ? C_ROUGE : C_ORANGE);
    }
    if (n == 0) texte("Aucun client. Appuyez sur N pour en ajouter un.", 50, 160, 18, C_GRIS);

    panneau(690, 84, 380, 452, "DETAIL DU CLIENT");
    if (n > 0 && selection < n) {
        Client* c = liste[selection];
        int y = 128;
        texte("Nom : " + c->nom, 706, y, 18, C_TEXTE);
        texte("Prenom : " + c->prenom, 706, y + 28, 18, C_TEXTE);
        texte("Telephone : " + c->telephone, 706, y + 56, 18, C_TEXTE);
        texte("CIN : " + c->cin, 706, y + 84, 18, C_TEXTE);
        texte("Souhaite : " + c->typeSouhaite + ", " + std::to_string(c->nuitsSouhaitees) +
                  " nuit(s)",
              706, y + 118, 18, C_BLEU);
        texte("Reservations :", 706, y + 156, 18, C_ACCENT);
        int k = 0;
        for (Reservation* r : hotel->reservationsEnCours(jour)) {
            if (r->clientId != c->id) continue;
            texte("Ch." + std::to_string(r->chambre->numero) + " : jour " +
                      std::to_string(r->jourArrivee) + " -> " + std::to_string(r->jourDepart()),
                  706, y + 184 + k * 24, 16, C_TEXTE);
            if (++k >= 4) break;
        }
        if (k == 0) texte("Aucune (le client attend)", 706, y + 184, 16, C_ORANGE);
    }
    texte("Un client sans reservation apres", 706, 456, 14, C_GRIS);
    texte("3 jours repart mecontent (-2 reputation).", 706, 474, 14, C_GRIS);
    texte("Le souhait non respecte coute 1 reputation.", 706, 492, 14, C_GRIS);

    aide("W/S : choisir   N : nouveau client   X : supprimer   F : rechercher   ECHAP : retour");
}

void Jeu::dessinerFormulaire() {
    DrawRectangle(0, 0, LARGEUR, HAUTEUR, Color{0, 0, 0, 185});
    int x = 250, y = 130, w = 600, h = 360;
    panneau(x, y, w, h, "NOUVEAU CLIENT - formulaire d'enregistrement");
    static const char* labels[4] = {"Nom", "Prenom", "Telephone", "Numero d'identification (CIN)"};
    bool blink = (static_cast<int>(GetTime() * 2) % 2) == 0;
    for (int i = 0; i < 4; i++) {
        int fy = y + 50 + i * 66;
        texte(labels[i], x + 24, fy, 16, C_GRIS);
        DrawRectangle(x + 24, fy + 22, w - 48, 30, C_FOND);
        DrawRectangleLines(x + 24, fy + 22, w - 48, 30, i == champActif ? C_ACCENT : C_PANEL2);
        texte(champs[i] + (i == champActif && blink ? "_" : ""), x + 32, fy + 28, 18, C_TEXTE);
    }
    texte("ENTREE : champ suivant / valider    HAUT/BAS : changer de champ    ECHAP : annuler",
          x + 24, y + h - 28, 14, C_GRIS);
}

// ----------------------------------------------------------------- chambres

void Jeu::dessinerChambres() {
    const std::vector<Chambre*>& chs = hotel->chambres;
    for (size_t i = 0; i < chs.size(); i++) {
        Chambre* ch = chs[i];
        int col = static_cast<int>(i) % 4, row = static_cast<int>(i) / 4;
        int x = 30 + col * 262, y = 84 + row * 218, w = 250, h = 210;
        bool sel = static_cast<int>(i) == selection;

        DrawRectangle(x, y, w, h, C_PANEL);
        DrawRectangle(x, y, w, 34, couleurType(ch->type()));
        DrawRectangleLines(x, y, w, h, sel ? C_ACCENT : C_PANEL2);
        if (sel) DrawRectangleLines(x + 1, y + 1, w - 2, h - 2, C_ACCENT);

        texte("Chambre " + std::to_string(ch->numero), x + 12, y + 7, 20, WHITE);
        texte(ch->type(), x + 12, y + 44, 18, C_TEXTE);
        texteDroite(std::to_string(ch->capacite()) + " pers.", x + w - 12, y + 46, 16, C_GRIS);
        texte(argent(ch->prixNuit()) + " / nuit", x + 12, y + 68, 18, C_ACCENT);

        Reservation* r = hotel->reservationAuJour(ch, jour);
        if (r) {
            texte("OCCUPEE", x + 12, y + 94, 18, C_ROUGE);
            texte(tronquer(r->clientNom, 24), x + 12, y + 116, 15, C_TEXTE);
            texte("Depart : jour " + std::to_string(r->jourDepart()), x + 12, y + 134, 15, C_GRIS);
        } else {
            texte("LIBRE", x + 12, y + 94, 18, C_VERT);
            Reservation* p = hotel->prochaineReservation(ch, jour);
            if (p)
                texte("Reservee : jour " + std::to_string(p->jourArrivee), x + 12, y + 116, 15,
                      C_BLEU);
        }
        texte("Proprete : " + std::to_string(ch->proprete) + "%", x + 12, y + 154, 15, C_TEXTE);
        barre(x + 12, y + 174, w - 24, 12, ch->proprete / 100.0f, couleurProprete(ch->proprete));
        texte("Amelio. " + std::to_string(ch->niveauAmelioration) + "/3   Nettoyage " +
                  argent(ch->coutNettoyage()),
              x + 12, y + 192, 13, C_GRIS);
    }
    aide("WASD : choisir une chambre   ENTREE : nettoyer la chambre   ECHAP : retour");
}

// ------------------------------------------------------------- reservations

void Jeu::dessinerReservations() {
    std::vector<Reservation*> liste = hotel->reservationsEnCours(jour);
    int n = static_cast<int>(liste.size());
    panneau(30, 84, 1040, 452, "RESERVATIONS EN COURS ET A VENIR (" + std::to_string(n) + ")");

    texte("ID", 44, 122, 14, C_GRIS);
    texte("CLIENT", 90, 122, 14, C_GRIS);
    texte("CHAMBRE", 330, 122, 14, C_GRIS);
    texte("ARRIVEE", 500, 122, 14, C_GRIS);
    texte("DEPART", 600, 122, 14, C_GRIS);
    texte("NUITS", 700, 122, 14, C_GRIS);
    texte("TOTAL", 780, 122, 14, C_GRIS);
    texte("STATUT", 890, 122, 14, C_GRIS);

    int offset = selection >= 10 ? selection - 9 : 0;
    for (int i = 0; i < 10 && offset + i < n; i++) {
        Reservation* r = liste[offset + i];
        int y = 142 + i * 31;
        ligneSel(38, y, 1024, 28, offset + i == selection);
        texte(std::to_string(r->id), 44, y + 6, 16, C_GRIS);
        texte(tronquer(r->clientNom, 24), 90, y + 6, 16, C_TEXTE);
        texte("N" + std::to_string(r->chambre->numero) + " " + r->chambre->type(), 330,
              y + 6, 16, C_TEXTE);
        texte("Jour " + std::to_string(r->jourArrivee), 500, y + 6, 16, C_TEXTE);
        texte("Jour " + std::to_string(r->jourDepart()), 600, y + 6, 16, C_TEXTE);
        texte(std::to_string(r->nuits), 700, y + 6, 16, C_TEXTE);
        texte(argent(r->total), 780, y + 6, 16, C_ACCENT);
        bool encours = r->jourArrivee <= jour;
        texte(std::string(encours ? "En cours" : "A venir") + (r->estPayee() ? " - Payee" : " - A payer"), 890,
              y + 6, 15, r->estPayee() ? C_VERT : C_ORANGE);
    }
    if (n == 0) texte("Aucune reservation. Appuyez sur N pour en creer une.", 50, 160, 18, C_GRIS);

    texte("Total des reservations effectuees : " + std::to_string(hotel->totalReservations), 44, 470,
          16, C_GRIS);
    texte("Le paiement est encaisse automatiquement au depart du client si vous ne le faites pas avant.", 44,
          496, 16, C_GRIS);

    if (etapeResa > 0) dessinerAssistantResa();
    else aide("W/S : choisir   N : nouvelle reservation   P : encaisser   X : annuler   ECHAP : retour");
}

void Jeu::dessinerAssistantResa() {
    DrawRectangle(0, 72, LARGEUR, 500, Color{0, 0, 0, 150});
    panneau(30, 84, 1040, 452, "NOUVELLE RESERVATION - etape " + std::to_string(etapeResa) + " / 3");
    static const char* etapes[3] = {"1. Client", "2. Chambre", "3. Dates"};
    for (int k = 0; k < 3; k++) {
        int x = 50 + k * 180;
        bool actif = (k + 1 == etapeResa);
        DrawRectangle(x, 124, 170, 26, actif ? C_ACCENT : C_PANEL2);
        texte(etapes[k], x + 10, 129, 16, actif ? C_FOND : C_GRIS);
    }

    const std::vector<Client*>& clients = hotel->clients;
    const std::vector<Chambre*>& chambres = hotel->chambres;

    if (etapeResa == 1) {
        int n = static_cast<int>(clients.size());
        int offset = resaClient >= 10 ? resaClient - 9 : 0;
        texte("Choisissez le client :", 50, 164, 18, C_TEXTE);
        for (int i = 0; i < 10 && offset + i < n; i++) {
            Client* c = clients[offset + i];
            int y = 192 + i * 30;
            ligneSel(44, y, 1000, 28, offset + i == resaClient);
            texte(tronquer(c->nomComplet(), 26), 56, y + 6, 16, C_TEXTE);
            texte(c->telephone, 330, y + 6, 16, C_GRIS);
            texte("Souhaite : " + c->typeSouhaite + ", " + std::to_string(c->nuitsSouhaitees) + " nuit(s)",
                  520, y + 6, 16, C_BLEU);
        }
        aide("W/S : choisir   ENTREE : suivant   ECHAP : annuler");
    } else if (etapeResa == 2) {
        int n = static_cast<int>(chambres.size());
        Client* cl = clients[resaClient];
        texte("Choisissez la chambre pour " + cl->nomComplet() + " (souhait : " + cl->typeSouhaite + ")",
              50, 164, 18, C_TEXTE);
        for (int i = 0; i < n && i < 10; i++) {
            Chambre* ch = chambres[i];
            int y = 192 + i * 30;
            ligneSel(44, y, 1000, 28, i == resaChambre);
            texte("Chambre " + std::to_string(ch->numero), 56, y + 6, 16, C_TEXTE);
            texte(ch->type(), 200, y + 6, 16, couleurType(ch->type()).r > 0 ? C_BLEU : C_TEXTE);
            texte(argent(ch->prixNuit()) + " / nuit", 330, y + 6, 16, C_ACCENT);
            texte(std::to_string(ch->capacite()) + " pers.", 500, y + 6, 16, C_GRIS);
            texte("Proprete " + std::to_string(ch->proprete) + "%", 600, y + 6, 16,
                  couleurProprete(ch->proprete));
            if (ch->type() == cl->typeSouhaite) texte("Correspond au souhait", 760, y + 6, 16, C_VERT);
        }
        aide("W/S : choisir   ENTREE : suivant   ECHAP : retour");
    } else {
        Client* cl = clients[resaClient];
        Chambre* ch = chambres[resaChambre];
        texte("Client : " + cl->nomComplet(), 60, 168, 20, C_TEXTE);
        texte("Souhait du client : " + cl->typeSouhaite + ", " + std::to_string(cl->nuitsSouhaitees) +
                  " nuit(s)",
              60, 196, 16, C_BLEU);
        texte("Chambre " + std::to_string(ch->numero) + " (" + ch->type() + ") - " +
                  argent(ch->prixNuit()) + " / nuit",
              60, 224, 20, C_TEXTE);

        int y = 270;
        ligneSel(50, y, 520, 34, resaChamp == 0);
        texte("Jour d'arrivee", 64, y + 8, 20, C_TEXTE);
        texteDroite("<  " + std::to_string(resaArrivee) + "  >", 556, y + 8, 20, C_ACCENT);
        y = 314;
        ligneSel(50, y, 520, 34, resaChamp == 1);
        texte("Nombre de nuits", 64, y + 8, 20, C_TEXTE);
        texteDroite("<  " + std::to_string(resaNuits) + "  >", 556, y + 8, 20, C_ACCENT);

        texte("Depart : jour " + std::to_string(resaArrivee + resaNuits), 60, 366, 18, C_TEXTE);
        double total = ch->prixNuit() * resaNuits;
        texte("Prix total : " + argent(total), 60, 396, 28, C_ACCENT);
        texte(argent(ch->prixNuit()) + " x " + std::to_string(resaNuits) + " nuit(s) = " + argent(total), 60,
              434, 16, C_GRIS);

        bool dispo = hotel->chambreDisponible(ch, resaArrivee, resaNuits);
        DrawRectangle(620, 270, 400, 60, dispo ? Color{30, 90, 60, 255} : Color{120, 40, 40, 255});
        texteCentre(dispo ? "CHAMBRE DISPONIBLE" : "CHAMBRE INDISPONIBLE", 820, 290, 22, C_TEXTE);
        if (ch->type() != cl->typeSouhaite)
            texte("Type different du souhait : -1 reputation au depart", 620, 350, 16, C_ORANGE);
        if (resaNuits != cl->nuitsSouhaitees)
            texte("Duree differente du souhait : -1 reputation au depart", 620, 374, 16, C_ORANGE);
        aide("W/S : champ   A/D : modifier   ENTREE : confirmer la reservation   ECHAP : retour");
    }
}

// ----------------------------------------------------------------- finances

void Jeu::dessinerFinances() {
    const Finance& f = hotel->finance;
    panneau(30, 84, 400, 452, "SITUATION FINANCIERE");
    texte("Budget initial", 46, 130, 18, C_GRIS);
    texteDroite(argent(f.budgetInitial), 414, 130, 18, C_TEXTE);
    texte("+ Revenus", 46, 164, 18, C_GRIS);
    texteDroite(argent(f.revenus), 414, 164, 18, C_VERT);
    texte("- Depenses", 46, 198, 18, C_GRIS);
    texteDroite(argent(f.depenses), 414, 198, 18, C_ROUGE);
    DrawLine(46, 232, 414, 232, C_PANEL2);
    texte("= Solde", 46, 246, 22, C_ACCENT);
    texteDroite(argent(f.solde()), 414, 246, 22, f.solde() < 0 ? C_ROUGE : C_VERT);
    texte("Solde = Budget + Revenus - Depenses", 46, 290, 14, C_GRIS);
    texte("Charges fixes par jour : " + argent(hotel->chargesQuotidiennes()), 46, 340, 16, C_ORANGE);
    texte("(salaires, electricite et eau,", 46, 362, 14, C_GRIS);
    texte(" prelevees a chaque fin de journee)", 46, 380, 14, C_GRIS);
    texte("Si le solde devient negatif :", 46, 430, 16, C_ROUGE);
    texte("c'est la faillite !", 46, 452, 16, C_ROUGE);

    panneau(450, 84, 620, 200, "DEPENSES MANUELLES");
    for (int i = 0; i < 4; i++) {
        int y = 124 + i * 36;
        bool sel = i == selection;
        ligneSel(458, y, 604, 32, sel);
        bool fait = hotel->depenseFaite(i, jour);
        int cout = hotel->coutDepense(i);
        texte(hotel->nomDepense(i), 470, y + 7, 18, sel ? C_ACCENT : C_TEXTE);
        if (fait) {
            texteDroite("fait aujourd'hui", 1050, y + 8, 16, C_GRIS);
        } else if (i == 1 && cout == 0) {
            texteDroite("tout est propre", 1050, y + 8, 16, C_GRIS);
        } else {
            texteDroite(argent(cout), 1050, y + 7, 18, f.peutPayer(cout) ? C_TEXTE : C_ROUGE);
        }
    }

    panneau(450, 296, 620, 240, "DERNIERES DEPENSES");
    const std::vector<Depense>& h = f.historique;
    int total = static_cast<int>(h.size());
    for (int i = 0; i < 7 && i < total; i++) {
        const Depense& d = h[total - 1 - i];
        int y = 336 + i * 27;
        texte("Jour " + std::to_string(d.jour), 466, y, 16, C_GRIS);
        texte(d.categorie, 560, y, 16, C_TEXTE);
        texteDroite("-" + argent(d.montant), 1050, y, 16, C_ROUGE);
    }
    if (total == 0) texte("Aucune depense pour le moment.", 466, 340, 16, C_GRIS);
    aide("W/S : choisir   ENTREE : payer la depense   ECHAP : retour");
}

// ------------------------------------------------------------ ameliorations

void Jeu::dessinerAmelioration() {
    panneau(30, 84, 1040, 452, "AMELIORER L'HOTEL");
    for (int i = 0; i < 4; i++) {
        int y = 126 + i * 100;
        bool sel = i == selection;
        DrawRectangle(40, y, 1020, 90, sel ? C_SEL : C_PANEL2);
        if (sel) DrawRectangleLines(40, y, 1020, 90, C_ACCENT);
        int niv = hotel->niveauAmelioration(i), max = hotel->niveauMaxAmelioration(i);
        texte(hotel->nomAmelioration(i), 60, y + 10, 22, sel ? C_ACCENT : C_TEXTE);
        texte(hotel->descriptionAmelioration(i), 60, y + 42, 16, C_GRIS);
        texte("Niveau " + std::to_string(niv) + " / " + std::to_string(max), 60, y + 64, 14, C_TEXTE);
        barre(160, y + 66, 220, 12, static_cast<float>(niv) / max, C_BLEU);
        if (niv >= max) {
            texteDroite("MAX", 1040, y + 30, 26, C_VERT);
        } else {
            int cout = hotel->coutAmelioration(i);
            texteDroite(argent(cout), 1040, y + 30, 26,
                        hotel->finance.peutPayer(cout) ? C_ACCENT : C_ROUGE);
        }
    }
    aide("W/S : choisir   ENTREE : acheter l'amelioration   ECHAP : retour");
}

// --------------------------------------------------------------- reputation

void Jeu::dessinerReputation() {
    int rep = hotel->reputation;
    panneau(30, 84, 500, 452, "REPUTATION");
    texteCentre(std::to_string(rep) + " / 100", 280, 130, 56, couleurProprete(rep));
    barre(60, 206, 440, 26, rep / 100.0f, couleurProprete(rep));
    std::string avis = rep >= 80 ? "Excellente" : rep >= 65 ? "Bonne" : rep >= 40 ? "Moyenne" : "Mauvaise";
    texteCentre("Reputation " + avis, 280, 246, 22, C_TEXTE);
    texte("Ce qui augmente la reputation :", 56, 300, 17, C_VERT);
    texte("- Chambres propres au depart du client", 66, 326, 15, C_TEXTE);
    texte("- Respecter le souhait du client", 66, 348, 15, C_TEXTE);
    texte("- Ameliorations, services, primes", 66, 370, 15, C_TEXTE);
    texte("Ce qui la diminue :", 56, 406, 17, C_ROUGE);
    texte("- Chambres sales (moins de 40%)", 66, 432, 15, C_TEXTE);
    texte("- Clients qui attendent trop longtemps", 66, 454, 15, C_TEXTE);
    texte("- Sejours interrompus ou souhaits ignores", 66, 476, 15, C_TEXTE);

    panneau(550, 84, 520, 452, "EVOLUTION DE LA REPUTATION");
    int gx = 600, gy = 140, gw = 440, gh = 340;
    for (int v = 0; v <= 100; v += 25) {
        int y = gy + gh - v * gh / 100;
        DrawLine(gx, y, gx + gw, y, C_PANEL2);
        texte(std::to_string(v), gx - 32, y - 8, 14, C_GRIS);
    }
    const std::vector<int>& h = hotel->historiqueReputation;
    int n = static_cast<int>(h.size());
    for (int i = 0; i < n; i++) {
        int x = gx + i * gw / Hotel::DUREE;
        int y = gy + gh - h[i] * gh / 100;
        if (i > 0) {
            int px = gx + (i - 1) * gw / Hotel::DUREE;
            int py = gy + gh - h[i - 1] * gh / 100;
            DrawLine(px, py, x, y, C_ACCENT);
        }
        DrawCircle(x, y, 3, C_ACCENT);
    }
    texte("Jour 1", gx - 10, gy + gh + 8, 14, C_GRIS);
    texteDroite("Jour 30", gx + gw + 10, gy + gh + 8, 14, C_GRIS);
    aide("ECHAP / ENTREE : retour");
}

// --------------------------------------------------------------- statistiques

void Jeu::dessinerStatistiques() {
    const Finance& f = hotel->finance;
    int nb = static_cast<int>(hotel->chambres.size());
    int occ = hotel->nbChambresOccupees(jour);
    panneau(30, 84, 500, 452, "STATISTIQUES");
    struct Ligne { std::string nom, valeur; };
    std::vector<Ligne> lignes = {
        {"Jour actuel", std::to_string(jour) + " / " + std::to_string(Hotel::DUREE)},
        {"Niveau de l'hotel", std::to_string(hotel->niveau)},
        {"Nombre de chambres", std::to_string(nb)},
        {"Chambres occupees", std::to_string(occ) + " / " + std::to_string(nb)},
        {"Taux d'occupation", std::to_string(static_cast<int>(hotel->tauxOccupation(jour) * 100)) + " %"},
        {"Clients presents", std::to_string(hotel->clients.size())},
        {"Clients servis", std::to_string(hotel->totalClientsServis)},
        {"Reservations totales", std::to_string(hotel->totalReservations)},
        {"Revenus totaux", argent(f.revenus)},
        {"Depenses totales", argent(f.depenses)},
        {"Solde", argent(f.solde())},
        {"Reputation", std::to_string(hotel->reputation) + " / 100"}};
    for (size_t i = 0; i < lignes.size(); i++) {
        int y = 126 + static_cast<int>(i) * 33;
        texte(lignes[i].nom, 50, y, 18, C_GRIS);
        texteDroite(lignes[i].valeur, 510, y, 18, C_TEXTE);
    }

    panneau(550, 84, 520, 452, "REVENUS PAR JOUR");
    int gx = 580, gy = 140, gw = 470, gh = 340;
    double maxVal = 1000.0;
    for (int d = 1; d <= Hotel::DUREE; d++) maxVal = std::max(maxVal, f.revenuDuJour(d));
    DrawLine(gx, gy + gh, gx + gw, gy + gh, C_GRIS);
    texte(argent(maxVal), gx, gy - 18, 14, C_GRIS);
    int bw = gw / Hotel::DUREE;
    for (int d = 1; d <= Hotel::DUREE; d++) {
        int h = static_cast<int>(f.revenuDuJour(d) / maxVal * gh);
        int x = gx + (d - 1) * bw;
        DrawRectangle(x + 1, gy + gh - h, bw - 2, h, d == jour ? C_ACCENT : C_BLEU);
        if (d % 5 == 0) texte(std::to_string(d), x, gy + gh + 6, 12, C_GRIS);
    }
    aide("ECHAP / ENTREE : retour");
}

// -------------------------------------------------------------------- bilan

void Jeu::dessinerBilan() {
    const Finance& f = hotel->finance;
    panneau(30, 84, 510, 452, "BILAN FINANCIER");
    int y = 128;
    texte("REVENUS", 50, y, 18, C_VERT);
    y += 28;
    for (const auto& kv : f.revenusParCategorie) {
        texte(kv.first, 66, y, 16, C_TEXTE);
        texteDroite("+" + argent(kv.second), 520, y, 16, C_VERT);
        y += 24;
    }
    if (f.revenusParCategorie.empty()) {
        texte("Aucun revenu pour le moment", 66, y, 16, C_GRIS);
        y += 24;
    }
    y += 12;
    texte("DEPENSES", 50, y, 18, C_ROUGE);
    y += 28;
    for (const auto& kv : f.depensesParCategorie()) {
        if (y > 470) break;
        texte(kv.first, 66, y, 16, C_TEXTE);
        texteDroite("-" + argent(kv.second), 520, y, 16, C_ROUGE);
        y += 24;
    }
    DrawLine(50, 492, 520, 492, C_PANEL2);
    texte("SOLDE", 50, 502, 20, C_ACCENT);
    texteDroite(argent(f.solde()), 520, 502, 20, f.solde() < 0 ? C_ROUGE : C_VERT);

    panneau(560, 84, 510, 452, "OBJECTIFS DE FIN DE PARTIE");
    bool okBudget = f.solde() >= Hotel::OBJECTIF_BUDGET;
    bool okRep = hotel->reputation >= Hotel::OBJECTIF_REPUTATION;
    texte(std::string(okBudget ? "[OK] " : "[  ] ") + "Budget >= " + std::to_string(Hotel::OBJECTIF_BUDGET) + " DH",
          580, 130, 20, okBudget ? C_VERT : C_TEXTE);
    texte("Actuel : " + argent(f.solde()), 620, 160, 16, C_GRIS);
    texte(std::string(okRep ? "[OK] " : "[  ] ") + "Reputation >= " + std::to_string(Hotel::OBJECTIF_REPUTATION),
          580, 200, 20, okRep ? C_VERT : C_TEXTE);
    texte("Actuelle : " + std::to_string(hotel->reputation), 620, 230, 16, C_GRIS);
    texte("Victoire : terminer les 30 jours avec les deux", 580, 290, 16, C_TEXTE);
    texte("objectifs atteints et sans faire faillite.", 580, 312, 16, C_TEXTE);
    texte("Defaite : solde negatif a la fin d'une journee.", 580, 350, 16, C_ROUGE);
    texte("Jours restants : " + std::to_string(Hotel::DUREE - jour), 580, 400, 18, C_ACCENT);
    aide("ECHAP / ENTREE : retour");
}

// ---------------------------------------------------------------------- fin

void Jeu::dessinerFin() {
    panneau(150, 110, 800, 410, "");
    std::string titre, sous;
    Color c = C_VERT;
    if (fin == Fin::VICTOIRE) {
        titre = "VICTOIRE !";
        sous = "Vous avez termine les 30 jours avec un hotel prospere.";
    } else if (fin == Fin::FAILLITE) {
        titre = "FAILLITE";
        sous = "Vous ne pouvez plus assurer les depenses de l'hotel.";
        c = C_ROUGE;
    } else {
        titre = "OBJECTIFS NON ATTEINTS";
        sous = "L'hotel a survecu, mais les objectifs ne sont pas remplis.";
        c = C_ORANGE;
    }
    texteCentre(titre, 550, 140, 52, c);
    texteCentre(sous, 550, 214, 20, C_TEXTE);

    const Finance& f = hotel->finance;
    texteCentre("Jour atteint : " + std::to_string(jour) + " / " + std::to_string(Hotel::DUREE), 550, 280, 20,
                C_TEXTE);
    texteCentre("Solde final : " + argent(f.solde()) + "  (objectif " + std::to_string(Hotel::OBJECTIF_BUDGET) +
                    " DH)",
                550, 314, 20, C_TEXTE);
    texteCentre("Reputation : " + std::to_string(hotel->reputation) + "  (objectif " +
                    std::to_string(Hotel::OBJECTIF_REPUTATION) + ")",
                550, 348, 20, C_TEXTE);
    texteCentre("Clients servis : " + std::to_string(hotel->totalClientsServis), 550, 382, 20, C_TEXTE);
    texteCentre("R / ENTREE : rejouer        ECHAP : quitter", 550, 460, 20, C_ACCENT);
}
