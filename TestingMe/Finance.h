#ifndef FINANCE_H
#define FINANCE_H

#include <map>
#include <string>
#include <vector>

#include "Depense.h"

// Solde = Budget + Revenus - Depenses
class Finance {
    friend class Hotel;
    friend class Jeu;

private:
    double budgetInitial;
    double revenus;
    double depenses;
    std::vector<Depense> historique;
    std::vector<double> revenusParJour;                 // index = numero du jour
    std::map<std::string, double> revenusParCategorie;

public:
    explicit Finance(double budgetInitial);

    void ajouterRevenu(double montant, int jour, const std::string& categorie);
    void enregistrerDepense(const std::string& categorie, double montant, int jour);
    bool peutPayer(double montant) const;
    double solde() const;
    double revenuDuJour(int jour) const;
    std::map<std::string, double> depensesParCategorie() const;
    // Sauvegarde : lignes F / FJ / FC / D
    std::vector<std::string> versFichier() const;
    // Lit une ligne deja decoupee ; renvoie false si le type d'enregistrement est inconnu.
    bool lireEnregistrement(const std::vector<std::string>& champs);
};

#endif
