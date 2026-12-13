#ifndef SUITE_H
#define SUITE_H

#include "Chambre.h"

class Suite : public Chambre {
public:
    explicit Suite(int numero);
    ~Suite() override;

    std::string type() const override;
    int capacite() const override;
    int coutNettoyage() const override;
    int bonusSatisfaction() const override;   // une suite satisfait davantage
};

#endif
