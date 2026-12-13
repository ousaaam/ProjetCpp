#ifndef CHAMBRESIMPLE_H
#define CHAMBRESIMPLE_H

#include "Chambre.h"

class ChambreSimple : public Chambre {
public:
    explicit ChambreSimple(int numero);
    ~ChambreSimple() override;

    std::string type() const override;
    int capacite() const override;
    int coutNettoyage() const override;
};

#endif
