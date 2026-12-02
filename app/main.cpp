#include "uincampus/uincampus.hpp"
#include <cstdlib>
#include <format>
#include <print>
#include <string>
#include <string_view>
#include <vector>
#include <span>
namespace {
enum class Suite { Continuer, Terminer, Erreur };

void afficherAide()
{
    std::println("Usage: uin-campus [--version] [--aide]");
    std::println("  --version   affiche la version");
    std::println("  --aide      affiche cette aide");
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

void afficherLigne(std::string_view libelle, std::string_view valeur)
{
    std::println("{:<24}{:>20}", libelle, valeur);
}

} // namespace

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
        std::println("UIN-Campus {} — Relevé d'un étudiant\n", uin::version());

        const std::string matricule = uin::lireTexteNonVide("Matricule : ");
        const std::string nom = uin::lireTexteNonVide("Nom : ");
        const std::string prenom = uin::lireTexteNonVide("Prénom : ");

        uin::Etudiant etudiant{matricule, nom, prenom};

        const int nbUE = uin::lireEntier("Nombre d'UE (1 à 30) : ", 1, 30);
        for (int i{1}; i <= nbUE; ++i) {
            std::println("\nUE {}", i);
            const std::string code = uin::lireTexteNonVide("  Code : ");
            const std::string intitule = uin::lireTexteNonVide("  Intitulé : ");
            const int credits = uin::lireEntier("  Crédits (1 à 30) : ", 1, 30);
            const double coefficient = static_cast<double>(
                uin::lireEntier("  Coefficient (1 à 10) : ", 1, 10));

            const uin::UE ue{code, intitule, credits, coefficient};
            const uin::Note note{uin::lireNote("  Note : ")};
            etudiant.enregistrerResultat(ue, note);
        }

        std::println("\n{:=<72}", "");
        std::println("Relevé de notes : {} ({})", etudiant.nomComplet(), etudiant.matricule());
        std::println("{:=<72}", "");
        std::println("{:<8} {:<30} {:>5} {:>8} {:>6} {}",
                     "Code", "Intitulé", "Coef", "Crédits", "Note", "Statut");
        std::println("{:-<72}", "");

        for (const auto& [ue, note] : etudiant.resultats()) {
            std::println("{:<8} {:<30} {:>5} {:>8} {:>6.2f} {}",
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
    } catch (const std::exception& e) {
        std::println(stderr, "Erreur : {}", e.what());
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
