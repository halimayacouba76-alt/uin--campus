#pragma once

#include "uincampus/regles.hpp"

namespace uin {

/// Note sur 20.
/// Invariant : la valeur est valide et comprise dans les bornes autorisées.
/// Objet valeur immuable : pour changer une note, on la remplace.
class Note {
public:
    /// @throws std::invalid_argument si la note est invalide
    explicit Note(double valeur);

    [[nodiscard]] double valeur() const { return valeur_; }
    [[nodiscard]] bool estValidante() const { return valeur_ >= seuilValidation; }
    [[nodiscard]] Mention mention() const { return mentionPour(valeur_); }
    [[nodiscard]] static Note depuisBareme(double valeur, double bareme);

private:
    double valeur_;
};

} // namespace uin
