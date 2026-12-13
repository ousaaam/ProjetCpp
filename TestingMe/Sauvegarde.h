#ifndef SAUVEGARDE_H
#define SAUVEGARDE_H

#include <string>
#include <vector>

// Outils pour le fichier de sauvegarde : un enregistrement par ligne,
// champs separes par des tabulations.
namespace sauvegarde {

using Champs = std::vector<std::string>;

// Remplace tabulations et retours a la ligne pour ne pas casser le format.
std::string nettoyer(const std::string& s);
// "a\tb\tc" -> {"a","b","c"}
Champs decouper(const std::string& ligne);
// Conversions strictes : lancent std::runtime_error si le texte est invalide.
int entier(const std::string& s);
double reel(const std::string& s);
std::string nombre(double v);

}  // namespace sauvegarde

#endif
