#include "uincampus/note.hpp"

#include <cmath>
#include <format>
#include <stdexcept>

namespace uin {

Note::Note(double valeur) : valeur_{valeur}
{
    if (std::isnan(valeur_) || valeur_ < 0.0 || valeur_ > 20.0) {
        throw std::invalid_argument(
            std::format("Note invalide : {} (attendu entre 0 et 20)", valeur_));
    }
}

} // namespace uin
