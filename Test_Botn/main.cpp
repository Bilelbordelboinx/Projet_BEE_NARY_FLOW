#include <iostream>
#include <string>
#include <cstdio>
#include <memory>
#include <array>
#include <cstdlib> // Pour std::system
#include <chrono>  // Pour le délai
#include <thread>  // Pour le délai

// Définition de la broche du bouton (GPIO 12)
const int PIN_BOUTON = 12;

// Fonction pour initialiser la broche (Équivalent de votre CCapteurBouton::initialiser)
bool initialiserBouton(int pin) {
    // Configuration : entrée (ip) et pull-up interne activé (pu)
    std::string cmd = "pinctrl set " + std::to_string(pin) + " ip pu 2>/dev/null";
    int result = std::system(cmd.c_str());

    // Sous Linux, 0 signifie que la commande s'est exécutée avec succès
    return (result == 0);
}

// Fonction pour lire l'état (Équivalent de votre CCapteurBouton::lireDonnees)
std::string lireEtatBouton(int pin) {
    std::string cmd = "pinctrl get " + std::to_string(pin);
    std::array<char, 128> buffer;
    std::string result;

    // Ouverture d'un pipe pour capturer le retour texte de la commande pinctrl
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(cmd.c_str(), "r"), pclose);
    if (!pipe) {
        return "ERREUR_PIPE";
    }

    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        result += buffer.data();
    }

    // Analyse du retour de pinctrl ("hi" = relâché / "lo" = appuyé)
    if (result.find("lo") != std::string::npos) {
        return "APPUYE";
    }
    else if (result.find("hi") != std::string::npos) {
        return "RELACHE";
    }

    return "ERREUR_LECTURE";
}

int main() {
    std::cout << "--- Initialisation du bouton sur le GPIO " << PIN_BOUTON << " ---" << std::endl;

    if (!initialiserBouton(PIN_BOUTON)) {
        std::cerr << "Erreur lors de l'initialisation avec pinctrl. L'outil est-il installé ?" << std::endl;
        return 1;
    }

    std::cout << "Initialisation réussie ! Lecture en cours (Ctrl+C pour quitter)..." << std::endl;

    // Boucle principale de lecture
    while (true) {
        std::string etat = lireEtatBouton(PIN_BOUTON);

        std::cout << "État du bouton : " << etat << std::endl;

        // Pause de 200 millisecondes pour ne pas surcharger le processeur
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    return 0;
}