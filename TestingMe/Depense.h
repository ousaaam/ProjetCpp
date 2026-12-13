#ifndef DEPENSE_H
#define DEPENSE_H

#include <string>

class Depense {
    friend class Finance;
    friend class Jeu;

private:
    std::string categorie;
    double montant;
    int jour;

public:
    Depense(const std::string& categorie, double montant, int jour);
};

#endif
