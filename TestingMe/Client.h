#ifndef CLIENT_H
#define CLIENT_H

#include <string>
#include <vector>

class Client {
    friend class Hotel;
    friend class Jeu;

private:
    static int prochainId;
    static int nbInstances;

    int id;
    std::string nom;
    std::string prenom;
    std::string telephone;
    std::string cin;
    int joursAttente;
    std::string typeSouhaite;   // "Simple", "Double" ou "Suite"
    int nuitsSouhaitees;

public:
    Client(const std::string& nom, const std::string& prenom,
           const std::string& telephone, const std::string& cin);
    ~Client();
    std::string nomComplet() const;
    static int compterInstances();

    bool correspond(const std::string& recherche) const;
    // Sauvegarde
    std::string versFichier() const;
    static Client* depuisFichier(const std::vector<std::string>& champs);
};

#endif
