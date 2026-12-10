#pragma once

#include <string>
#include <string_view>

namespace souffle::json {

/** Échappe une chaîne pour l'insérer entre guillemets dans du JSON. */
std::string escape(std::string_view s);

/** "valeur" entre guillemets, échappée. */
std::string str(std::string_view s);

/** Nombre avec une décimale, ex. 12.5 ; NaN et infini deviennent null. */
std::string num(double v);

}  // namespace souffle::json
