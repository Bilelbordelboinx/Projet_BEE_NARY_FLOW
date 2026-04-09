#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>

float read_sys_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return -999.0f;

    std::string val;
    file >> val;
    file.close();
    return std::stof(val) / 1000.0f; // Les valeurs sont stockées en milli-unités
}

int main() {
    // Le chemin peut varier légèrement (iio:device0 ou device1)
    std::string base_path = "/sys/bus/iio/devices/iio:device0/";

    float temp = read_sys_file(base_path + "in_temp_input");
    float hum = read_sys_file(base_path + "in_humidityrelative_input");

    if (temp < -900 || hum < -900) {
        std::cerr << "Erreur : Impossible de lire le DHT22. Vérifiez le branchement sur le GPIO." << std::endl;
        return 1;
    }

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "--- Ruche Mère : Données DHT22 ---" << std::endl;
    std::cout << "Température : " << temp << " °C" << std::endl;
    std::cout << "Humidité    : " << hum << " %" << std::endl;

    return 0;
}