#include "uincampus/etudiant.hpp"
#include <cassert>
#include <format>
#include <initializer_list>
#include <stdexcept>
#include <utility>

namespace uin {

Etudiant::Etudiant(Identite identite)
: Personne{EtatCivil{.nom = std::move(identite.nom), .prenom = std::move(identite.prenom)}},
  matricule_{std::move(identite.matricule)}
{
    if (matricule_.empty()) {
        throw std::invalid_argument("Étudiant : le matricule est obligatoire");
}
}
void Etudiant::enregistrerResultat(UE ue, Note note) {
  for (ResultatUE &resultat : resultats_) {
    if (resultat.ue.code() == ue.code()) {
      resultat.note = note;
      return;
    }
  }
  resultats_.emplace_back(std::move(ue), note);
}

double Etudiant::moyenne() const {
  assert(aDesResultats() && "Etudiant::moyenne() : aucun résultat");

  double sommePonderee{0.0};
  double sommeCoefficients{0.0};
  for (const auto &[ue, note] : resultats_) {
    sommePonderee += note.valeur() * ue.coefficient();
    sommeCoefficients += ue.coefficient();
  }
  return sommePonderee / sommeCoefficients;
}

int Etudiant::creditsObtenus() const {
  int total{0};
  for (const auto &[ue, note] : resultats_) {
    if (note.estValidante()) {
      total += ue.credits();
    }
  }
  return total;
}

int Etudiant::creditsInscrits() const {
  int total{0};
  for (const auto &resultat : resultats_) {
    total += resultat.ue.credits();
  }
  return total;
}

Mention Etudiant::mention() const { return mentionPour(moyenne()); }

} // namespace uin
