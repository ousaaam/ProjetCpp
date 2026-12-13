#ifndef HOTEL_H
#define HOTEL_H

#include <string>
#include <vector>

#include "Chambre.h"
#include "Client.h"
#include "Finance.h"
#include "Reservation.h"

struct Resultat {
    bool ok;
    std::string message;
};

class Hotel {
    friend class Jeu;

public:
    static constexpr int DUREE = 30;
    static constexpr int BUDGET_INITIAL = 10000;
    static constexpr int OBJECTIF_BUDGET = 35000;
    static constexpr int OBJECTIF_REPUTATION = 65;
    static constexpr int MAX_CLIENTS = 16;

private:
    Finance finance;
    std::vector<Chambre*> chambres;          // pointeurs polymorphes
    std::vector<Client*> clients;
    std::vector<Reservation*> reservations;
    int reputation;
    int niveau;
    int niveauEquipements;
    int niveauChambres;
    int niveauServices;
    int totalClientsServis;
    int totalReservations;
    int prochainNumero;
    int dernierJourDepense[4];
    std::vector<int> historiqueReputation;

    void ajusterReputation(int delta);
    void ajouterChambre(Chambre* c);
    Client* genererClientAleatoire();
    void retirerClient(int id);
    Client* trouverClient(int id) const;

public:
    Hotel();
    ~Hotel();
    Hotel(const Hotel&) = delete;
    Hotel& operator=(const Hotel&) = delete;

    // Clients
    Resultat ajouterClient(const std::string& nom, const std::string& prenom,
                           const std::string& tel, const std::string& cin);
    Resultat supprimerClient(int id, int jour);
    std::vector<Client*> rechercherClient(const std::string& texte) const;
    bool clientAReservation(int id, int jour) const;

    // Chambres
    Reservation* reservationAuJour(const Chambre* ch, int jour) const;
    Reservation* prochaineReservation(const Chambre* ch, int jour) const;
    bool estOccupee(const Chambre* ch, int jour) const;
    int nbChambresOccupees(int jour) const;
    double tauxOccupation(int jour) const;
    Resultat nettoyerChambre(Chambre* ch, int jour);
    Resultat nettoyerTout(int jour);

    // Reservations
    bool chambreDisponible(const Chambre* ch, int debut, int nuits) const;
    std::vector<Reservation*> reservationsEnCours(int jour) const;
    Resultat creerReservation(Client* client, Chambre* ch, int debut, int nuits, int jour);
    Resultat annulerReservation(int id, int jour);
    Resultat encaisser(int id, int jour);

    // Finances
    int chargesQuotidiennes() const;
    std::string nomDepense(int type) const;
    int coutDepense(int type) const;
    bool depenseFaite(int type, int jour) const;
    Resultat depenseManuelle(int type, int jour);

    // Ameliorations (0 equipements, 1 chambres, 2 services, 3 niveau de l'hotel)
    std::string nomAmelioration(int type) const;
    std::string descriptionAmelioration(int type) const;
    int coutAmelioration(int type) const;
    int niveauAmelioration(int type) const;
    int niveauMaxAmelioration(int type) const;
    Resultat ameliorer(int type, int jour);

    // Deroulement du jeu
    std::vector<std::string> accueillirClients();
    std::vector<std::string> finDeJournee(int jour);
    bool enFaillite() const;
    bool objectifsAtteints() const;

    // Sauvegarde / chargement (lignes de texte). charger() ne modifie rien si le fichier est invalide.
    std::vector<std::string> versFichier() const;
    bool charger(const std::vector<std::string>& lignes);
};

#endif
