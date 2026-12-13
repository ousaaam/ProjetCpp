#ifndef RESERVATION_H
#define RESERVATION_H

#include <string>

#include "Chambre.h"

// Association : une reservation relie un client (par son id) a une chambre (pointeur)
class Reservation {
    friend class Hotel;
    friend class Jeu;

private:
    static int prochainId;

    int id;
    int clientId;
    std::string clientNom;
    Chambre* chambre;
    int jourArrivee;
    int nuits;
    double total;
    bool payee;

public:
    Reservation(int clientId, const std::string& clientNom, Chambre* chambre,
                int jourArrivee, int nuits);
    ~Reservation();
    int jourDepart() const;   // jour du depart (le matin)
    bool estPayee() const;
    void payer();

    bool occupeAuJour(int jour) const;
    bool chevauche(int debut, int nbNuits) const;
    std::string versFichier() const;
};

#endif
