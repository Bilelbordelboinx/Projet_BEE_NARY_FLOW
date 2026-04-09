#include <iostream>
#include <vector>
#include <cstdint>
#include <unistd.h>
#include <limits>
#include <pigpio.h>
#include <sys/socket.h>
#include <netinet/in.h>

extern "C" {
#include "arm.h"
}

using namespace std;
#define GPIO4 4

// Structure pour la réception Socket (doit être identique sur la ruche .67)
struct DonneesDHT {
    float temperature;
    float humidite;
};

class RucheConnectee {
private:
    arm_t myArm;
    bool active;

public:
    RucheConnectee() : active(false) {
        if (gpioInitialise() < 0) throw "Erreur PIGPIO (Vérifiez si pigpiod tourne)";

        // Reset/Activation du module via GPIO4
        gpioSetMode(GPIO4, PI_OUTPUT);
        gpioWrite(GPIO4, 1);
        sleep(2);

        // Initialisation de la liaison série avec le module ARM
        if (armInit(&myArm, (void*)"/dev/ttyAMA0") != ARM_ERR_NONE) throw "Erreur Série (/dev/ttyAMA0)";

        armSetMode(&myArm, ARM_MODE_LORAWAN);
        armUpdateConfig(&myArm);

        active = true;
        cout << "✅ Module LoRaWAN initialisé." << endl;
    }

    ~RucheConnectee() {
        if (active) {
            gpioWrite(GPIO4, 0);
            gpioTerminate();
        }
    }

    void envoyerForce(const vector<uint8_t>& payload) {
        cout << "📡 Transmission vers TTN... " << flush;
        // Utilisation de la bibliothèque arm.h pour l'envoi radio
        armSend(&myArm, (uint8_t*)payload.data(), (uint8_t)payload.size());
        cout << "✨ Succès." << endl;
    }
};

int main() {
    try {
        RucheConnectee ruche;

        // --- CONFIGURATION DU SERVEUR DE SOCKET ---
        int server_fd = socket(AF_INET, SOCK_STREAM, 0);
        int opt = 1;
        setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        struct sockaddr_in address;
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = INADDR_ANY; // Écoute sur toutes les interfaces
        address.sin_port = htons(8080);

        if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
            throw "Erreur Bind : Le port 8080 est peut-être déjà utilisé.";
        }

        listen(server_fd, 3);
        cout << "🚀 Passerelle en attente de données (Port 8080)..." << endl;

        while (true) {
            int new_socket = accept(server_fd, nullptr, nullptr);
            if (new_socket < 0) continue;

            DonneesDHT recu;
            // On lit la structure envoyée par la ruche distante
            if (read(new_socket, &recu, sizeof(recu)) > 0) {
                cout << "\n[SOCKET] Données reçues : T=" << recu.temperature << "°C, H=" << recu.humidite << "%" << endl;

                // --- CONSTRUCTION DU PAYLOAD TTN (TYPE 1) ---
                vector<uint8_t> p;
                p.push_back(1);                  // Octet 0 : Type de message (1 = Données)
                p.push_back(1);                  // Octet 1 : ID de la ruche (Fixé à 1 comme demandé)
                p.push_back((int8_t)recu.temperature); // Octet 2 : Température (tronquée à l'entier)
                p.push_back((uint8_t)recu.humidite);   // Octet 3 : Humidité (tronquée à l'entier)

                // Octets 4-5 : Poids (W) mis à 0
                uint16_t wf = 0;
                p.push_back(wf >> 8);
                p.push_back(wf & 0xFF);

                // --- ENVOI RADIO ---
                ruche.envoyerForce(p);
            }
            close(new_socket);
        }

    }
    catch (const char* msg) {
        cerr << "❌ Erreur critique : " << msg << endl;
        return 1;
    }
    return 0;
}