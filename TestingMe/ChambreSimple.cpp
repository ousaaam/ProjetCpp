#include "ChambreSimple.h"

ChambreSimple::ChambreSimple(int numero) : Chambre(numero, 200.0) {}
ChambreSimple::~ChambreSimple() {}

std::string ChambreSimple::type() const { return "Simple"; }
int ChambreSimple::capacite() const { return 1; }
int ChambreSimple::coutNettoyage() const { return 30; }
