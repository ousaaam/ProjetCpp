#include "Suite.h"

Suite::Suite(int numero) : Chambre(numero, 600.0) {}
Suite::~Suite() {}

std::string Suite::type() const { return "Suite"; }
int Suite::capacite() const { return 4; }
int Suite::coutNettoyage() const { return 70; }
int Suite::bonusSatisfaction() const { return 2; }
