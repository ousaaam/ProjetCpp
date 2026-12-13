#include "ChambreDouble.h"

ChambreDouble::ChambreDouble(int numero) : Chambre(numero, 350.0) {}
ChambreDouble::~ChambreDouble() {}

std::string ChambreDouble::type() const { return "Double"; }
int ChambreDouble::capacite() const { return 2; }
int ChambreDouble::coutNettoyage() const { return 40; }
