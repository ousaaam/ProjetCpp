#include "Sauvegarde.h"

#include <cstdlib>
#include <sstream>
#include <stdexcept>

namespace sauvegarde {

std::string nettoyer(const std::string& s) {
    std::string r = s;
    for (char& c : r)
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    return r;
}

Champs decouper(const std::string& ligne) {
    Champs res;
    std::string cur;
    for (char c : ligne) {
        if (c == '\t') {
            res.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    res.push_back(cur);
    return res;
}

int entier(const std::string& s) {
    char* fin = nullptr;
    long v = std::strtol(s.c_str(), &fin, 10);
    if (s.empty() || *fin != '\0') throw std::runtime_error("entier invalide : " + s);
    return static_cast<int>(v);
}

double reel(const std::string& s) {
    char* fin = nullptr;
    double v = std::strtod(s.c_str(), &fin);
    if (s.empty() || *fin != '\0') throw std::runtime_error("nombre invalide : " + s);
    return v;
}

std::string nombre(double v) {
    std::ostringstream o;
    o.precision(15);
    o << v;
    return o.str();
}

}  // namespace sauvegarde
