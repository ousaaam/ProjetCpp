#include "Chambre.h"

#include <algorithm>

Chambre::Chambre(int numero, double prixBase)
    : numero(numero), prixBase(prixBase), proprete(100), niveauAmelioration(0) {}

Chambre::~Chambre() {}

int Chambre::bonusSatisfaction() const { return 0; }

double Chambre::prixNuit() const {
    return prixBase * (1.0 + 0.10 * niveauAmelioration);
}


void Chambre::salir(int points) { proprete = std::max(0, proprete - points); }
void Chambre::nettoyer() { proprete = 100; }
void Chambre::ameliorer() { niveauAmelioration++; }

std::string Chambre::versFichier() const {
    return "R\t" + type() + "\t" + std::to_string(numero) + "\t" + std::to_string(proprete) +
           "\t" + std::to_string(niveauAmelioration);
}
