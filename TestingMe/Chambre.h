#ifndef CHAMBRE_H
#define CHAMBRE_H

#include <string>

// Classe mere abstraite des chambres (polymorphisme)
class Chambre {
    friend class Hotel;
    friend class Jeu;
    friend class Reservation;

protected:
    int numero;
    double prixBase;
    int proprete;            // 0..100
    int niveauAmelioration;  // 0..3

public:
    Chambre(int numero, double prixBase);
    virtual ~Chambre();

    // Fonctions virtuelles pures : redefinies dans chaque classe derivee
    virtual std::string type() const = 0;
    virtual int capacite() const = 0;
    virtual int coutNettoyage() const = 0;

    // Fonctions virtuelles avec comportement par defaut
    virtual int bonusSatisfaction() const;
    virtual double prixNuit() const;

    void salir(int points);
    void nettoyer();
    void ameliorer();
    std::string versFichier() const;
};

#endif
