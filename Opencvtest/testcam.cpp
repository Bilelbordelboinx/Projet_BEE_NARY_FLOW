#include <opencv2/opencv.hpp>
#include <iostream>

int main() {
    // Pipeline GStreamer pour faire le pont entre libcamera et OpenCV
    std::string pipeline = "libcamerasrc ! video/x-raw, width=640, height=480 ! videoconvert ! appsink";

    cv::VideoCapture cap(pipeline, cv::CAP_GSTREAMER);

    if (!cap.isOpened()) {
        std::cerr << "Erreur : Impossible d'ouvrir le flux GStreamer !" << std::endl;
        return -1;
    }

    cv::Mat frame;
    // On ignore les 5 premières images pour laisser le temps au capteur de s'initialiser
    for (int i = 0; i < 5; i++) { cap >> frame; }

    if (!frame.empty()) {
        cv::imwrite("bravo.jpg", frame);
        std::cout << "Gagné ! Image enregistrée sous 'bravo.jpg'" << std::endl;
    }
    else {
        std::cerr << "L'image est toujours vide. Vérifie si une autre application utilise la caméra." << std::endl;
    }

    cap.release();
    return 0;
}