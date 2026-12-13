#include "Hotel.h"

#include <algorithm>
#include <cstdlib>

#include "ChambreDouble.h"
#include "ChambreSimple.h"
#include "Suite.h"

namespace {
const std::vector<std::string> PRENOMS = {"Youssef", "Fatima", "Omar", "Salma", "Hamza", "Khadija",
                                          "Mehdi", "Imane", "Anas", "Sara", "Karim", "Nadia",
                                          "Reda", "Hajar", "Ayoub", "Zineb"};
const std::vector<std::string> NOMS = {"Benani", "El Idrissi", "Alaoui", "Tazi", "Berrada",
                                       "Chraibi", "Lahlou", "Fassi", "Amrani", "Bennis",
                                       "Mansouri", "Zniber", "Kettani", "Skalli"};

std::string chiffres(int n) {
    std::string s;
    for (int i = 0; i < n; i++) s += static_cast<char>('0' + std::rand() % 10);
    return s;
}

std::string argent(double v) { return std::to_string(static_cast<long long>(v + 0.5)) + " DH"; }
}

// ---------------------------------------------------------------- construction

Hotel::Hotel()
    : finance(BUDGET_INITIAL), reputation(50), niveau(1), niveauEquipements(0),
      niveauChambres(0), niveauServices(0), totalClientsServis(0), totalReservations(0),
      prochainNumero(1) {
    for (int i = 0; i < 4; i++) dernierJourDepense[i] = 0;
    // 5 chambres au depart : 2 simples, 2 doubles, 1 suite
    ajouterChambre(new ChambreSimple(prochainNumero++));
    ajouterChambre(new ChambreSimple(prochainNumero++));
    ajouterChambre(new ChambreDouble(prochainNumero++));
    ajouterChambre(new ChambreDouble(prochainNumero++));
    ajouterChambre(new Suite(prochainNumero++));
    historiqueReputation.push_back(reputation);
}

Hotel::~Hotel() {
    for (Reservation* r : reservations) delete r;
    for (Client* c : clients) delete c;
    for (Chambre* ch : chambres) delete ch;
}

void Hotel::ajouterChambre(Chambre* c) { chambres.push_back(c); }

void Hotel::ajusterReputation(int delta) {
    reputation = std::max(0, std::min(100, reputation + delta));
    historiqueReputation.back() = reputation;
}

// ---------------------------------------------------------------------- acces


// -------------------------------------------------------------------- clients

Client* Hotel::genererClientAleatoire() {
    std::string prenom = PRENOMS[std::rand() % PRENOMS.size()];
    std::string nom = NOMS[std::rand() % NOMS.size()];
    std::string tel = "06" + chiffres(8);
    std::string cin;
    cin += static_cast<char>('A' + std::rand() % 26);
    cin += static_cast<char>('A' + std::rand() % 26);
    cin += chiffres(6);

    Client* c = new Client(nom, prenom, tel, cin);
    int t = std::rand() % 10;
    std::string type = t < 4 ? "Simple" : (t < 8 ? "Double" : "Suite");
    c->typeSouhaite = type;
    c->nuitsSouhaitees = 1 + std::rand() % 4;
    clients.push_back(c);
    return c;
}

Client* Hotel::trouverClient(int id) const {
    for (Client* c : clients)
        if (c->id == id) return c;
    return nullptr;
}

void Hotel::retirerClient(int id) {
    for (size_t i = 0; i < clients.size(); i++) {
        if (clients[i]->id == id) {
            delete clients[i];
            clients.erase(clients.begin() + i);
            return;
        }
    }
}

Resultat Hotel::ajouterClient(const std::string& nom, const std::string& prenom,
                              const std::string& tel, const std::string& cin) {
    if (static_cast<int>(clients.size()) >= MAX_CLIENTS)
        return {false, "Reception pleine (" + std::to_string(MAX_CLIENTS) + " clients max)."};
    Client* c = new Client(nom, prenom, tel, cin);
    int t = std::rand() % 10;
    c->typeSouhaite = t < 4 ? "Simple" : (t < 8 ? "Double" : "Suite");
    c->nuitsSouhaitees = 1 + std::rand() % 4;
    clients.push_back(c);
    return {true, "Client ajoute : " + c->nomComplet()};
}

Resultat Hotel::supprimerClient(int id, int jour) {
    Client* c = trouverClient(id);
    if (!c) return {false, "Client introuvable."};
    std::string nom = c->nomComplet();
    for (size_t i = reservations.size(); i-- > 0;) {
        Reservation* r = reservations[i];
        if (r->clientId == id && r->jourDepart() > jour) {
            if (r->estPayee()) finance.enregistrerDepense("Remboursement", r->total, jour);
            delete r;
            reservations.erase(reservations.begin() + i);
        }
    }
    retirerClient(id);
    return {true, "Client supprime : " + nom};
}

std::vector<Client*> Hotel::rechercherClient(const std::string& texte) const {
    std::vector<Client*> res;
    for (Client* c : clients)
        if (c->correspond(texte)) res.push_back(c);
    return res;
}

bool Hotel::clientAReservation(int id, int jour) const {
    for (const Reservation* r : reservations)
        if (r->clientId == id && r->jourDepart() > jour) return true;
    return false;
}

// ------------------------------------------------------------------- chambres

Reservation* Hotel::reservationAuJour(const Chambre* ch, int jour) const {
    for (Reservation* r : reservations)
        if (r->chambre == ch && r->occupeAuJour(jour)) return r;
    return nullptr;
}

Reservation* Hotel::prochaineReservation(const Chambre* ch, int jour) const {
    Reservation* best = nullptr;
    for (Reservation* r : reservations) {
        if (r->chambre != ch || r->jourArrivee <= jour) continue;
        if (!best || r->jourArrivee < best->jourArrivee) best = r;
    }
    return best;
}

bool Hotel::estOccupee(const Chambre* ch, int jour) const {
    return reservationAuJour(ch, jour) != nullptr;
}

int Hotel::nbChambresOccupees(int jour) const {
    int n = 0;
    for (const Chambre* ch : chambres)
        if (estOccupee(ch, jour)) n++;
    return n;
}

double Hotel::tauxOccupation(int jour) const {
    if (chambres.empty()) return 0.0;
    return static_cast<double>(nbChambresOccupees(jour)) / chambres.size();
}

Resultat Hotel::nettoyerChambre(Chambre* ch, int jour) {
    if (!ch) return {false, "Chambre invalide."};
    if (ch->proprete >= 100) return {false, "La chambre est deja propre."};
    int cout = ch->coutNettoyage();
    if (!finance.peutPayer(cout)) return {false, "Budget insuffisant pour le nettoyage."};
    finance.enregistrerDepense("Nettoyage", cout, jour);
    ch->nettoyer();
    return {true, "Chambre " + std::to_string(ch->numero) + " nettoyee (-" + argent(cout) + ")"};
}

Resultat Hotel::nettoyerTout(int jour) {
    int cout = 0;
    for (const Chambre* ch : chambres)
        if (ch->proprete < 100) cout += ch->coutNettoyage();
    if (cout == 0) return {false, "Toutes les chambres sont deja propres."};
    if (!finance.peutPayer(cout)) return {false, "Budget insuffisant pour le nettoyage general."};
    finance.enregistrerDepense("Nettoyage", cout, jour);
    for (Chambre* ch : chambres) ch->nettoyer();
    return {true, "Nettoyage general effectue (-" + argent(cout) + ")"};
}

// --------------------------------------------------------------- reservations

bool Hotel::chambreDisponible(const Chambre* ch, int debut, int nuits) const {
    for (const Reservation* r : reservations)
        if (r->chambre == ch && r->chevauche(debut, nuits)) return false;
    return true;
}

std::vector<Reservation*> Hotel::reservationsEnCours(int jour) const {
    std::vector<Reservation*> res;
    for (Reservation* r : reservations)
        if (r->jourDepart() > jour) res.push_back(r);
    std::sort(res.begin(), res.end(), [](const Reservation* a, const Reservation* b) {
        if (a->jourArrivee != b->jourArrivee)
            return a->jourArrivee < b->jourArrivee;
        return a->id < b->id;
    });
    return res;
}

Resultat Hotel::creerReservation(Client* client, Chambre* ch, int debut, int nuits, int jour) {
    if (!client || !ch) return {false, "Client ou chambre invalide."};
    if (nuits < 1) return {false, "Il faut au moins une nuit."};
    if (debut < jour) return {false, "La date d'arrivee est deja passee."};
    if (debut + nuits > DUREE + 1) return {false, "Le sejour depasse la fin de la partie."};
    if (!chambreDisponible(ch, debut, nuits)) return {false, "Chambre indisponible sur ces dates."};

    Reservation* r = new Reservation(client->id, client->nomComplet(), ch, debut, nuits);
    reservations.push_back(r);
    totalReservations++;
    client->joursAttente = 0;
    return {true, "Reservation confirmee : " + argent(r->total) + " (" +
                      std::to_string(nuits) + " nuit(s))"};
}

Resultat Hotel::annulerReservation(int id, int jour) {
    for (size_t i = 0; i < reservations.size(); i++) {
        Reservation* r = reservations[i];
        if (r->id != id) continue;
        if (r->jourDepart() <= jour) return {false, "Reservation deja terminee."};
        bool commence = r->jourArrivee <= jour;
        if (r->estPayee()) finance.enregistrerDepense("Remboursement", r->total, jour);
        std::string nom = r->clientNom;
        delete r;
        reservations.erase(reservations.begin() + i);
        if (commence) {
            ajusterReputation(-2);
            return {true, "Sejour interrompu pour " + nom + " (-2 reputation)"};
        }
        return {true, "Reservation de " + nom + " annulee."};
    }
    return {false, "Reservation introuvable."};
}

Resultat Hotel::encaisser(int id, int jour) {
    for (Reservation* r : reservations) {
        if (r->id != id) continue;
        if (r->estPayee()) return {false, "Cette reservation est deja payee."};
        finance.ajouterRevenu(r->total, jour, "Reservations");
        r->payer();
        return {true, "Paiement encaisse : +" + argent(r->total)};
    }
    return {false, "Reservation introuvable."};
}

// ------------------------------------------------------------------- finances

int Hotel::chargesQuotidiennes() const {
    int salaires = 250 + 60 * niveau;
    int energie = 80 + 20 * static_cast<int>(chambres.size());
    return salaires + energie;
}

std::string Hotel::nomDepense(int type) const {
    static const char* noms[4] = {"Prime aux employes", "Nettoyage general",
                                  "Reparation des equipements", "Achat de materiel"};
    return noms[type];
}

int Hotel::coutDepense(int type) const {
    switch (type) {
        case 0: return 300;
        case 1: {
            int cout = 0;
            for (const Chambre* ch : chambres)
                if (ch->proprete < 100) cout += ch->coutNettoyage();
            return cout;
        }
        case 2: return 200;
        default: return 250;
    }
}

bool Hotel::depenseFaite(int type, int jour) const {
    return type != 1 && dernierJourDepense[type] == jour;
}

Resultat Hotel::depenseManuelle(int type, int jour) {
    if (type == 1) return nettoyerTout(jour);
    if (depenseFaite(type, jour)) return {false, "Deja effectue aujourd'hui."};
    int cout = coutDepense(type);
    if (!finance.peutPayer(cout)) return {false, "Budget insuffisant."};
    static const char* categories[4] = {"Salaires (primes)", "Nettoyage", "Reparations",
                                        "Achat de materiel"};
    finance.enregistrerDepense(categories[type], cout, jour);
    dernierJourDepense[type] = jour;
    int gain = (type == 2) ? 2 : 1;
    ajusterReputation(gain);
    return {true, nomDepense(type) + " : -" + argent(cout) + " (+" + std::to_string(gain) +
                      " reputation)"};
}

// -------------------------------------------------------------- ameliorations

std::string Hotel::nomAmelioration(int type) const {
    static const char* noms[4] = {"Nouveaux equipements", "Ameliorer les chambres",
                                  "Ameliorer les services", "Augmenter le niveau de l'hotel"};
    return noms[type];
}

std::string Hotel::descriptionAmelioration(int type) const {
    static const char* desc[4] = {
        "Moins de salissure des chambres et +3 reputation.",
        "Toutes les chambres : +10% de prix par nuit et +2 reputation.",
        "Revenus annexes a chaque depart, meilleure satisfaction, +4 reputation.",
        "Ajoute une nouvelle chambre, hausse les charges, +5 reputation (reputation requise)."};
    return desc[type];
}

int Hotel::niveauAmelioration(int type) const {
    switch (type) {
        case 0: return niveauEquipements;
        case 1: return niveauChambres;
        case 2: return niveauServices;
        default: return niveau - 1;
    }
}

int Hotel::niveauMaxAmelioration(int type) const {
    switch (type) {
        case 0: return 5;
        case 3: return 2;
        default: return 3;
    }
}

int Hotel::coutAmelioration(int type) const {
    switch (type) {
        case 0: return 800 + 400 * niveauEquipements;
        case 1: return 1500 + 1000 * niveauChambres;
        case 2: return 1000 + 500 * niveauServices;
        default: return 3000 * niveau;
    }
}

Resultat Hotel::ameliorer(int type, int jour) {
    if (niveauAmelioration(type) >= niveauMaxAmelioration(type))
        return {false, "Niveau maximum deja atteint."};
    int cout = coutAmelioration(type);
    if (!finance.peutPayer(cout)) return {false, "Budget insuffisant (" + argent(cout) + " requis)."};
    if (type == 3) {
        int requis = 40 + 10 * niveau;
        if (reputation < requis)
            return {false, "Reputation insuffisante (" + std::to_string(requis) + " requis)."};
    }

    finance.enregistrerDepense("Amelioration", cout, jour);
    switch (type) {
        case 0:
            niveauEquipements++;
            ajusterReputation(3);
            break;
        case 1:
            niveauChambres++;
            for (Chambre* ch : chambres) ch->ameliorer();
            ajusterReputation(2);
            break;
        case 2:
            niveauServices++;
            ajusterReputation(4);
            break;
        default:
            niveau++;
            if (niveau == 2) ajouterChambre(new ChambreDouble(prochainNumero++));
            else ajouterChambre(new Suite(prochainNumero++));
            ajusterReputation(5);
            break;
    }
    return {true, nomAmelioration(type) + " : -" + argent(cout)};
}

// -------------------------------------------------------------------- le jeu

std::vector<std::string> Hotel::accueillirClients() {
    std::vector<std::string> msgs;
    int nb = 1 + std::rand() % 2;
    if (reputation >= 70) nb++;
    if (niveau >= 2) nb++;
    for (int i = 0; i < nb; i++) {
        if (static_cast<int>(clients.size()) >= MAX_CLIENTS) break;
        Client* c = genererClientAleatoire();
        msgs.push_back("Nouveau client : " + c->nomComplet() + " (" + c->typeSouhaite + ", " +
                       std::to_string(c->nuitsSouhaitees) + " nuit(s))");
    }
    return msgs;
}

std::vector<std::string> Hotel::finDeJournee(int jour) {
    std::vector<std::string> msgs;
    const int nouveauJour = jour + 1;

    // 1. La nuit : les chambres occupees se salissent
    const int salissure = std::max(6, 12 - niveauEquipements);
    for (Reservation* r : reservations)
        if (r->occupeAuJour(jour)) r->chambre->salir(salissure);

    // 2. Departs du matin
    std::vector<int> partis;
    for (Reservation* r : reservations) {
        if (r->jourDepart() != nouveauJour) continue;
        Chambre* ch = r->chambre;

        if (!r->estPayee()) {
            finance.ajouterRevenu(r->total, jour, "Reservations");
            r->payer();
            msgs.push_back("Paiement encaisse au depart de " + r->clientNom + " : +" +
                           argent(r->total));
        }
        if (niveauServices > 0) {
            double extra = 20.0 * niveauServices * r->nuits;
            finance.ajouterRevenu(extra, jour, "Services supplementaires");
            msgs.push_back("Services supplementaires factures : +" + argent(extra));
        }

        int p = ch->proprete;
        int delta;
        if (p >= 70) delta = 2 + ch->bonusSatisfaction() + niveauServices;
        else if (p >= 40) delta = 0;
        else delta = -3;

        Client* c = trouverClient(r->clientId);
        if (c) {
            if (c->typeSouhaite != ch->type()) delta -= 1;
            if (c->nuitsSouhaitees != r->nuits) delta -= 1;
        }
        ajusterReputation(delta);
        totalClientsServis++;
        msgs.push_back(r->clientNom + " quitte la chambre " + std::to_string(ch->numero) +
                       " (" + (delta >= 0 ? "+" : "") + std::to_string(delta) + " reputation)");
        partis.push_back(r->clientId);
    }
    for (int id : partis) {
        if (!clientAReservation(id, nouveauJour)) retirerClient(id);
    }

    // 3. Charges quotidiennes (salaires, electricite, eau)
    int charges = chargesQuotidiennes();
    int salaires = 250 + 60 * niveau;
    finance.enregistrerDepense("Salaires", salaires, jour);
    finance.enregistrerDepense("Electricite et eau", charges - salaires, jour);
    msgs.push_back("Charges du jour : -" + argent(charges) + " (salaires, electricite, eau)");

    // 4. Chambres tres sales : probleme non resolu
    int sales = 0;
    for (const Chambre* ch : chambres)
        if (ch->proprete < 30) sales++;
    if (sales > 0) {
        ajusterReputation(-1);
        msgs.push_back(std::to_string(sales) + " chambre(s) tres sale(s) : -1 reputation");
    }

    // 5. Clients qui attendent trop longtemps
    for (size_t i = clients.size(); i-- > 0;) {
        Client* c = clients[i];
        if (clientAReservation(c->id, nouveauJour)) {
            c->joursAttente = 0;
            continue;
        }
        c->joursAttente++;
        if (c->joursAttente >= 3) {
            msgs.push_back(c->nomComplet() + " est parti sans reservation (-2 reputation)");
            ajusterReputation(-2);
            delete c;
            clients.erase(clients.begin() + i);
        }
    }

    historiqueReputation.push_back(reputation);
    return msgs;
}

bool Hotel::enFaillite() const { return finance.solde() < 0; }

bool Hotel::objectifsAtteints() const {
    return finance.solde() >= OBJECTIF_BUDGET && reputation >= OBJECTIF_REPUTATION;
}

// ------------------------------------------------------------- sauvegarde
#include <stdexcept>

#include "Sauvegarde.h"

std::vector<std::string> Hotel::versFichier() const {
    std::vector<std::string> l;
    l.push_back("H\t" + std::to_string(reputation) + "\t" + std::to_string(niveau) + "\t" +
                std::to_string(niveauEquipements) + "\t" + std::to_string(niveauChambres) + "\t" +
                std::to_string(niveauServices) + "\t" + std::to_string(totalClientsServis) + "\t" +
                std::to_string(totalReservations) + "\t" + std::to_string(prochainNumero) + "\t" +
                std::to_string(dernierJourDepense[0]) + "\t" + std::to_string(dernierJourDepense[1]) +
                "\t" + std::to_string(dernierJourDepense[2]) + "\t" +
                std::to_string(dernierJourDepense[3]));
    std::string hr = "HR";
    for (int v : historiqueReputation) hr += "\t" + std::to_string(v);
    l.push_back(hr);
    for (const std::string& s : finance.versFichier()) l.push_back(s);
    for (const Chambre* c : chambres) l.push_back(c->versFichier());
    for (const Client* c : clients) l.push_back(c->versFichier());
    for (const Reservation* r : reservations) l.push_back(r->versFichier());
    return l;
}

bool Hotel::charger(const std::vector<std::string>& lignes) {
    using namespace sauvegarde;
    Finance nouvelleFinance(BUDGET_INITIAL);
    std::vector<Chambre*> nvChambres;
    std::vector<Client*> nvClients;
    std::vector<Reservation*> nvReservations;
    std::vector<int> nvHistorique;
    int v[12] = {0};
    bool entete = false;
    int maxClient = 0, maxResa = 0;

    auto nettoyerTout = [&]() {
        for (Reservation* r : nvReservations) delete r;
        for (Client* c : nvClients) delete c;
        for (Chambre* c : nvChambres) delete c;
    };

    try {
        for (const std::string& ligne : lignes) {
            Champs f = decouper(ligne);
            const std::string& t = f[0];
            if (t == "H" && f.size() == 13) {
                for (int i = 0; i < 12; i++) v[i] = entier(f[i + 1]);
                entete = true;
            } else if (t == "HR") {
                nvHistorique.clear();
                for (size_t i = 1; i < f.size(); i++) nvHistorique.push_back(entier(f[i]));
            } else if (t == "R" && f.size() == 5) {
                int num = entier(f[2]);
                Chambre* c = nullptr;
                if (f[1] == "Simple") c = new ChambreSimple(num);
                else if (f[1] == "Double") c = new ChambreDouble(num);
                else if (f[1] == "Suite") c = new Suite(num);
                else throw std::runtime_error("type de chambre inconnu");
                c->proprete = std::max(0, std::min(100, entier(f[3])));
                c->niveauAmelioration = std::max(0, std::min(3, entier(f[4])));
                nvChambres.push_back(c);
            } else if (t == "C") {
                Client* c = Client::depuisFichier(f);
                if (!c) throw std::runtime_error("client invalide");
                nvClients.push_back(c);
                maxClient = std::max(maxClient, c->id);
            } else if (t == "V") {
                if (f.size() != 9) throw std::runtime_error("reservation invalide");
                int num = entier(f[4]);
                Chambre* ch = nullptr;
                for (Chambre* c : nvChambres)
                    if (c->numero == num) ch = c;
                if (!ch) throw std::runtime_error("chambre introuvable");
                Reservation* r = new Reservation(entier(f[2]), f[3], ch, entier(f[5]), entier(f[6]));
                r->id = entier(f[1]);
                r->total = reel(f[7]);
                r->payee = entier(f[8]) != 0;
                nvReservations.push_back(r);
                maxResa = std::max(maxResa, r->id);
            } else if (!nouvelleFinance.lireEnregistrement(f)) {
                throw std::runtime_error("enregistrement inconnu");
            }
        }
        if (!entete || nvChambres.empty() || nvHistorique.empty())
            throw std::runtime_error("sauvegarde incomplete");
    } catch (const std::exception&) {
        nettoyerTout();
        return false;
    }

    // Tout est valide : on remplace l'etat actuel.
    for (Reservation* r : reservations) delete r;
    for (Client* c : clients) delete c;
    for (Chambre* c : chambres) delete c;
    chambres = nvChambres;
    clients = nvClients;
    reservations = nvReservations;
    finance = nouvelleFinance;
    historiqueReputation = nvHistorique;
    reputation = v[0];
    niveau = v[1];
    niveauEquipements = v[2];
    niveauChambres = v[3];
    niveauServices = v[4];
    totalClientsServis = v[5];
    totalReservations = v[6];
    prochainNumero = v[7];
    for (int i = 0; i < 4; i++) dernierJourDepense[i] = v[8 + i];
    Client::prochainId = maxClient + 1;
    Reservation::prochainId = maxResa + 1;
    return true;
}
