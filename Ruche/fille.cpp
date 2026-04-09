#include <iostream>
#include <fstream>
#include <string>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <iomanip>

struct DonneesDHT {
    float temperature;
    float humidite;
};

float read_sys_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return -999.0f;

    std::string val;
    if (!(file >> val)) return -999.0f;
    file.close();

    try {
        return std::stof(val) / 1000.0f;
    }
    catch (...) {
        return -999.0f;
    }
}

int main() {
    std::string base_path = "/sys/bus/iio/devices/iio:device0/";
    const char* IP_MERE = "192.168.2.76";

    std::cout << "Demarrage de la Ruche (Envoi vers " << IP_MERE << ")..." << std::endl;

    while (true) {
        DonneesDHT data;
        data.temperature = read_sys_file(base_path + "in_temp_input");
        data.humidite = read_sys_file(base_path + "in_humidityrelative_input");

        if (data.temperature > -900) {
            int sock = socket(AF_INET, SOCK_STREAM, 0);
            struct sockaddr_in serv_addr;
            serv_addr.sin_family = AF_INET;
            serv_addr.sin_port = htons(8080);
            inet_pton(AF_INET, IP_MERE, &serv_addr.sin_addr);

            // Timeout de connexion pour ne pas bloquer si la mère est éteinte
            struct timeval tv;
            tv.tv_sec = 2;
            tv.tv_usec = 0;
            setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, (const char*)&tv, sizeof tv);

            if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) == 0) {
                send(sock, &data, sizeof(data), 0);
                std::cout << "Donnees envoyees : " << data.temperature << "°C" << std::endl;
            }
            else {
                std::cerr << "Mere injoignable..." << std::endl;
            }
            close(sock);
        }
        else {
            std::cerr << "Erreur de lecture capteur (Fichier vide ou absent)" << std::endl;
        }

        sleep(5); // Le DHT22 a besoin de repos entre deux lectures
    }
    return 0;
}