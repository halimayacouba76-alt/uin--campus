
#include "uincampus/uincampus.hpp"

#include <cstddef>
#include <cstdlib>
#include <format>
#include <print>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {
enum class Suite { Continuer, Terminer, Erreur };

void afficherAide()
{
    std::println("Usage: uin-campus [--version] [--aide]");
    std::println("  --version  affiche la version");
    std::println("  --aide     affiche cette aide");
}

[[nodiscard]] Suite traiterOptions(std::span<char*> arguments)
{
    if (arguments.size() <= 1) {
        return Suite::Continuer;
    }
    for (const std::string_view option : arguments.subspan(1)) {
        if (option == "--version") {
            std::println("{}", uin::informationsConstruction());
            return Suite::Terminer;
        }
        if (option == "--aide") {
            afficherAide();
            return Suite::Terminer;
        }
        std::println(stderr, "Option inconnue : {}", option);
        afficherAide();
        return Suite::Erreur;
    }
    return Suite::Continuer;
}

} // namespace

[[nodiscard]] uin::EtatCivil saisirEtatCivil()
{
    return {
        .nom = uin::lireTexteNonVide("  Nom : "),
        .prenom = uin::lireTexteNonVide("  Prénom : "),
    };
}

[[nodiscard]] uin::Grade saisirGrade()
{
    std::println("  1. Assistant  2. Maître-assistant  3. Maître de conférences  4. Professeur");
    return static_cast<uin::Grade>(uin::lireEntier("  Grade (1 à 4) : ", 1, 4) - 1);
}

/// Affiche le rôle et le nom d'un signataire, quel que soit son type de personne.
void afficherSignataire(std::string_view role, const uin::Personne& personne)
{
    std::println("{:<26}{}", role, personne.nomComplet()); // type statique : Personne
}

uin::UE saisirUE(int numero)
{
    std::println("\nUE {}", numero);
    const std::string code = uin::lireTexteNonVide("  Code : ");
    const std::string intitule = uin::lireTexteNonVide("  Intitulé : ");
    const int credits = uin::lireEntier("  Crédits (1 à 30) : ", 1, 30);
    const double coefficient = static_cast<double>(
        uin::lireEntier("  Coefficient (1 à 10) : ", 1, 10));
    return uin::UE{code, intitule, credits, coefficient};
}

void afficherReleve(const uin::Etudiant& etudiant,
                    const uin::Enseignant& responsable,
                    const uin::Administratif& agent)
{
    std::println("\n{:=<72}", "");
    std::println("Relevé de notes : {} ({})", etudiant.nomComplet(), etudiant.matricule());
    std::println("{:=<72}", "");
    std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}",
                 "Code", "Intitulé", "Coef", "Crédits", "Note", "Statut");
    std::println("{:-<72}", "");

    for (const auto& [ue, note] : etudiant.resultats()) {
        std::println("{:<8} {:<30} {:>5.1f} {:>8} {:>6.2f} {}",
                     ue.code(),
                     ue.intitule(),
                     ue.coefficient(),
                     ue.credits(),
                     note.valeur(),
                     note.estValidante() ? "Validée" : "Non validée");
    }

    std::println("{:-<72}", "");
    if (etudiant.aDesResultats()) {
        const double moyenne = uin::arrondir(etudiant.moyenne());
        std::println("Moyenne : {:.2f} | Crédits : {} / {} | Mention : {}",
                     moyenne,
                     etudiant.creditsObtenus(),
                     etudiant.creditsInscrits(),
                     uin::libelle(uin::mentionPour(moyenne)));
    }
    std::println("{:-<72}", "");
    afficherSignataire("Visa du responsable :", responsable);
    afficherSignataire("Établi par :", agent);
}

void afficherClassement(const uin::Promotion& promotion, const uin::Enseignant& responsable)
{
    std::println("\n{:=<64}", "");
    std::println("Classement {} ({} étudiant(s))", promotion.nom(), promotion.effectif());
    std::println("Responsable : {} ({})", responsable.nomComplet(), responsable.grade());
    std::println("{:=<64}", "");
    int rang{1};
    for (const uin::Etudiant* e : promotion.classement()) {
        std::println("{:>3}. {:<32} {:>6.2f} {}", rang++, e->nomComplet(),
                     uin::arrondir(e->moyenne()), uin::libelle(e->mention()));
    }
}

int main(int argc, char* argv[])
{
    if (argc > 1 && std::string_view{argv[1]} == "--version") {
        std::println("uin-campus {}", uin::version());
        return EXIT_SUCCESS;
    }
    switch (traiterOptions(std::span<char*>(argv, static_cast<std::size_t>(argc)))) {
    case Suite::Continuer:
        break;
    case Suite::Terminer:
        return EXIT_SUCCESS;
    case Suite::Erreur:
        return EXIT_FAILURE;
    }

    try {
        std::println("UIN-Campus {} — Saisie d'une promotion\n", uin::version());
        uin::Promotion promotion{uin::lireTexteNonVide("Nom de la promotion : ")};

        std::println("\nResponsable pédagogique");
        uin::EtatCivil etatCivilResponsable = saisirEtatCivil();
        const uin::Grade grade = saisirGrade();
        const uin::Enseignant responsable{
            std::move(etatCivilResponsable),
            grade,
            uin::lireTexteNonVide("  Spécialité : "),
        };

        std::println("\nAgent de scolarité");
        const uin::Administratif agent{
            saisirEtatCivil(),
            "Scolarité",
            uin::lireTexteNonVide("  Fonction : "),
        };

        // 1. Les UE du semestre, saisies une seule fois
        const int nbUE = uin::lireEntier("\nNombre d'UE du semestre (1 à 30) : ", 1, 30);
        std::vector<uin::UE> ues;
        ues.reserve(static_cast<std::size_t>(nbUE));
        for (int i{1}; i <= nbUE; ++i) {
            ues.push_back(saisirUE(i));
        }

        // 2. Les étudiants et leurs notes
        const int nbEtudiants = uin::lireEntier("\nNombre d'étudiants (1 à 100) : ", 1, 100);
        for (int i{1}; i <= nbEtudiants; ++i) {
            std::println("\nÉtudiant {}", i);
            uin::Etudiant etudiant{{
                .matricule = uin::lireTexteNonVide("  Matricule : "),
                .nom = uin::lireTexteNonVide("  Nom : "),
                .prenom = uin::lireTexteNonVide("  Prénom : "),
            }};

            for (const uin::UE& ue : ues) {
                const double note = uin::lireNote(std::format("  Note en {} : ", ue.code()));
                etudiant.enregistrerResultat(ue, uin::Note{note});
            }

            try {
                promotion.inscrire(std::move(etudiant));
            } catch (const std::invalid_argument& e) {
                std::println(stderr, "  {} — étudiant ignoré", e.what());
            }
        }

        // 3. Relevés individuels et classement
        for (const uin::Etudiant& e : promotion.etudiants()) {
            afficherReleve(e, responsable, agent);
        }
        afficherClassement(promotion, responsable);
    } catch (const std::exception& e) {
        std::println(stderr, "Erreur : {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
