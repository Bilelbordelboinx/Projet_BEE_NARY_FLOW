#include <iostream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <iomanip>

struct DonneesDHT {
    float temperature;
    float humidite;
};

int main() {
    int server_fd, new_socket;
    struct sockaddr_in address;
    int opt = 1;
    int addrlen = sizeof(address);

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("Socket failed");
        return -1;
    }

    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8080);

    if (bind(server_fd, (struct sockaddr*)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        return -1;
    }

    listen(server_fd, 5);
    std::cout << "--- RUCHE MERE : En attente de données (Port 8080) ---" << std::endl;

    while (true) {
        new_socket = accept(server_fd, (struct sockaddr*)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) continue;

        DonneesDHT reception;
        int bytes_read = read(new_socket, &reception, sizeof(reception));

        if (bytes_read > 0) {
            std::cout << "[RECEPTION] ";
            std::cout << std::fixed << std::setprecision(1);
            std::cout << "Temp: " << reception.temperature << "°C | ";
            std::cout << "Hum: " << reception.humidite << "%" << std::endl;
        }
        close(new_socket);
    }
    return 0;
}