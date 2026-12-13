#include "Finance.h"

Finance::Finance(double budgetInitial)
    : budgetInitial(budgetInitial), revenus(0.0), depenses(0.0), revenusParJour(40, 0.0) {}

void Finance::ajouterRevenu(double montant, int jour, const std::string& categorie) {
    revenus += montant;
    revenusParCategorie[categorie] += montant;
    if (jour >= 0 && jour < static_cast<int>(revenusParJour.size()))
        revenusParJour[jour] += montant;
}

void Finance::enregistrerDepense(const std::string& categorie, double montant, int jour) {
    depenses += montant;
    historique.push_back(Depense(categorie, montant, jour));
}

bool Finance::peutPayer(double montant) const { return solde() >= montant; }

double Finance::solde() const { return budgetInitial + revenus - depenses; }

double Finance::revenuDuJour(int jour) const {
    if (jour < 0 || jour >= static_cast<int>(revenusParJour.size())) return 0.0;
    return revenusParJour[jour];
}


std::map<std::string, double> Finance::depensesParCategorie() const {
    std::map<std::string, double> res;
    for (const Depense& d : historique) res[d.categorie] += d.montant;
    return res;
}

// ------------------------------------------------------------- sauvegarde
#include "Sauvegarde.h"

std::vector<std::string> Finance::versFichier() const {
    using sauvegarde::nombre;
    using sauvegarde::nettoyer;
    std::vector<std::string> l;
    l.push_back("F\t" + nombre(budgetInitial) + "\t" + nombre(revenus) + "\t" + nombre(depenses));
    std::string j = "FJ";
    for (double v : revenusParJour) j += "\t" + nombre(v);
    l.push_back(j);
    for (const auto& kv : revenusParCategorie)
        l.push_back("FC\t" + nettoyer(kv.first) + "\t" + nombre(kv.second));
    for (const Depense& d : historique)
        l.push_back("D\t" + nettoyer(d.categorie) + "\t" + nombre(d.montant) + "\t" +
                    std::to_string(d.jour));
    return l;
}

bool Finance::lireEnregistrement(const std::vector<std::string>& f) {
    using namespace sauvegarde;
    const std::string& t = f[0];
    if (t == "F" && f.size() == 4) {
        budgetInitial = reel(f[1]);
        revenus = reel(f[2]);
        depenses = reel(f[3]);
        return true;
    }
    if (t == "FJ") {
        revenusParJour.clear();
        for (size_t i = 1; i < f.size(); i++) revenusParJour.push_back(reel(f[i]));
        if (revenusParJour.size() < 40) revenusParJour.resize(40, 0.0);
        return true;
    }
    if (t == "FC" && f.size() == 3) {
        revenusParCategorie[f[1]] = reel(f[2]);
        return true;
    }
    if (t == "D" && f.size() == 4) {
        historique.push_back(Depense(f[1], reel(f[2]), entier(f[3])));
        return true;
    }
    return false;
}
