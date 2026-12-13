#ifndef CHAMBREDOUBLE_H
#define CHAMBREDOUBLE_H

#include "Chambre.h"

class ChambreDouble : public Chambre {
public:
    explicit ChambreDouble(int numero);
    ~ChambreDouble() override;

    std::string type() const override;
    int capacite() const override;
    int coutNettoyage() const override;
};

#endif
