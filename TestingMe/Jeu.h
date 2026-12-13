#ifndef JEU_H
#define JEU_H

#include <string>
#include <vector>

#include "Hotel.h"

// Gere la fenetre raylib, le menu, les jours et les regles du jeu.
// Navigation : W/S = haut/bas, A/D = gauche/droite, ENTREE = valider, ECHAP/Q = retour.
class Jeu {
private:
    enum class Ecran {
        MENU, CLIENTS, CHAMBRES, RESERVATIONS, FINANCES,
        AMELIORATION, REPUTATION, STATISTIQUES, BILAN, FIN
    };
    enum class Fin { AUCUNE, VICTOIRE, FAILLITE, OBJECTIFS };

    Hotel* hotel;
    int jour;
    Ecran ecran;
    Fin fin;
    bool quitter;
    int selection;

    // Messages
    std::vector<std::string> journal;
    std::string notif;
    bool notifOk;
    float notifTemps;

    // Ecran clients
    bool formulaireActif;
    int champActif;
    std::string champs[4];
    bool rechercheActive;
    std::string recherche;

    // Assistant de reservation (0 = liste, 1 client, 2 chambre, 3 dates)
    int etapeResa;
    int resaClient;
    int resaChambre;
    int resaArrivee;
    int resaNuits;
    int resaChamp;

    void nouvellePartie();
    void ajouterJournal(const std::string& message);
    void notifier(const Resultat& r);
    void allerA(Ecran e);
    void ouvrirMenu(int numero);
    void passerJourSuivant();
    void sauvegarder();
    void charger();
    std::vector<Client*> clientsAffiches() const;

    void mettreAJour();
    void majMenu();
    void majClients();
    void majFormulaireClient();
    void majChambres();
    void majReservations();
    void majFinances();
    void majAmelioration();
    void majSimple();
    void majFin();

    void dessiner();
    void dessinerEntete();
    void dessinerPied();
    void dessinerMenu();
    void dessinerClients();
    void dessinerFormulaire();
    void dessinerChambres();
    void dessinerReservations();
    void dessinerAssistantResa();
    void dessinerFinances();
    void dessinerAmelioration();
    void dessinerReputation();
    void dessinerStatistiques();
    void dessinerBilan();
    void dessinerFin();

public:
    Jeu();
    ~Jeu();
    Jeu(const Jeu&) = delete;
    Jeu& operator=(const Jeu&) = delete;

    void executer();
};

#endif
