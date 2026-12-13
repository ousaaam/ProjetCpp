#include "Client.h"

#include <algorithm>
#include <cctype>

int Client::prochainId = 1;
int Client::nbInstances = 0;

namespace {
std::string minuscule(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
}

Client::Client(const std::string& nom, const std::string& prenom,
               const std::string& telephone, const std::string& cin)
    : id(prochainId++), nom(nom), prenom(prenom), telephone(telephone), cin(cin),
      joursAttente(0), typeSouhaite("Simple"), nuitsSouhaitees(1) {
    nbInstances++;
}

Client::~Client() {
    nbInstances--;
}

std::string Client::nomComplet() const { return prenom + " " + nom; }


bool Client::correspond(const std::string& recherche) const {
    std::string q = minuscule(recherche);
    if (q.empty()) return true;
    return minuscule(nom).find(q) != std::string::npos ||
           minuscule(prenom).find(q) != std::string::npos ||
           minuscule(telephone).find(q) != std::string::npos ||
           minuscule(cin).find(q) != std::string::npos;
}

int Client::compterInstances() { return nbInstances; }

// ------------------------------------------------------------- sauvegarde
#include "Sauvegarde.h"

std::string Client::versFichier() const {
    using sauvegarde::nettoyer;
    return "C\t" + std::to_string(id) + "\t" + nettoyer(nom) + "\t" + nettoyer(prenom) + "\t" +
           nettoyer(telephone) + "\t" + nettoyer(cin) + "\t" + std::to_string(joursAttente) +
           "\t" + typeSouhaite + "\t" + std::to_string(nuitsSouhaitees);
}

Client* Client::depuisFichier(const std::vector<std::string>& f) {
    if (f.size() != 9) return nullptr;
    int ancienId = prochainId;
    Client* c = new Client(f[2], f[3], f[4], f[5]);
    c->id = sauvegarde::entier(f[1]);
    c->joursAttente = sauvegarde::entier(f[6]);
    c->typeSouhaite = f[7];
    c->nuitsSouhaitees = sauvegarde::entier(f[8]);
    prochainId = ancienId;   // le compteur est regle par Hotel apres le chargement
    return c;
}
