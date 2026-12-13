#include "Reservation.h"

int Reservation::prochainId = 1;

Reservation::Reservation(int clientId, const std::string& clientNom, Chambre* chambre,
                         int jourArrivee, int nuits)
    : id(prochainId++), clientId(clientId), clientNom(clientNom), chambre(chambre),
      jourArrivee(jourArrivee), nuits(nuits),
      total(chambre->prixNuit() * nuits), payee(false) {}

Reservation::~Reservation() {}

int Reservation::jourDepart() const { return jourArrivee + nuits; }
bool Reservation::estPayee() const { return payee; }
void Reservation::payer() { payee = true; }

bool Reservation::occupeAuJour(int jour) const {
    return jour >= jourArrivee && jour < jourDepart();
}

bool Reservation::chevauche(int debut, int nbNuits) const {
    return debut < jourDepart() && jourArrivee < debut + nbNuits;
}

std::string Reservation::versFichier() const {
    std::string nom = clientNom;
    for (char& c : nom)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return "V\t" + std::to_string(id) + "\t" + std::to_string(clientId) + "\t" + nom + "\t" +
           std::to_string(chambre->numero) + "\t" + std::to_string(jourArrivee) + "\t" +
           std::to_string(nuits) + "\t" + std::to_string(total) + "\t" + (payee ? "1" : "0");
}
