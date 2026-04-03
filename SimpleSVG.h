
#pragma once
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <Eigen>

// Stałe konfiguracyjne wykresu
const int IMG_WIDTH = 800;
const int IMG_HEIGHT = 600;
const int MARGIN = 60; // Margines na osie

class SimpleSVG {
    std::ofstream file;
    double xMin, xMax, yMin, yMax;
    double scaleX, scaleY;

    double mapX(double x) { return MARGIN + (x - xMin) * scaleX; }
    double mapY(double y) { return IMG_HEIGHT - MARGIN - (y - yMin) * scaleY; }

public:
    SimpleSVG(const std::string& filename, const std::string& title, double x_min, double x_max, double y_min, double y_max) 
        : xMin(x_min), xMax(x_max), yMin(y_min), yMax(y_max) {
        
        file.open(filename);
        if (!file.is_open()) {
            std::cerr << "Błąd: Nie można otworzyć pliku SVG: " << filename << std::endl;
            return;
        }

        file << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\" "
             << "width=\"" << IMG_WIDTH << "\" height=\"" << IMG_HEIGHT << "\">\n";
        
        // Tło
        file << "<rect width=\"100%\" height=\"100%\" fill=\"white\"/>\n";
        
        // Obliczanie skali
        if (std::abs(yMax - yMin) < 1e-9) { yMax += 1.0; yMin -= 1.0; }
        scaleX = (IMG_WIDTH - 2 * MARGIN) / (xMax - xMin);
        scaleY = (IMG_HEIGHT - 2 * MARGIN) / (yMax - yMin);

        // Tytuł
        file << "<text x=\"" << IMG_WIDTH / 2 << "\" y=\"" << MARGIN / 2 + 10 << "\" "
             << "font-family=\"Arial\" font-size=\"24\" font-weight=\"bold\" text-anchor=\"middle\" fill=\"black\">"
             << title << "</text>\n";

        drawGrid();
    }

    ~SimpleSVG() {
        if (file.is_open()) {
            file << "</svg>";
            file.close();
        }
    }

    void drawGrid() {
        file << "<g stroke=\"#e0e0e0\" stroke-width=\"1\"> \n";
        //file << "<g stroke=\"#e0e0e0\" stroke-width=\"1\" stroke-dasharray=\"5,5\">\n";
        
        int steps = 10;
        // Osie X
        for (int i = 0; i <= steps; ++i) {
            double x = xMin + (xMax - xMin) * i / steps;
            double px = mapX(x);
            file << "<line x1=\"" << px << "\" y1=\"" << MARGIN << "\" x2=\"" << px << "\" y2=\"" << IMG_HEIGHT - MARGIN << "\"/>\n";
            // Tekst osi X
            file << "<text x=\"" << px << "\" y=\"" << IMG_HEIGHT - MARGIN + 25 
                 << "\" font-family=\"Verdana\" font-size=\"14\" text-anchor=\"middle\" fill=\"black\">"
                 << std::fixed << std::setprecision(1) << x << "</text>\n";
        }
        // Osie Y
        for (int i = 0; i <= steps; ++i) {
            double y = yMin + (yMax - yMin) * i / steps;
            double py = mapY(y);
            // Tekst osi Y (obrócony)
            file << "<text x=\"" << MARGIN - 15 << "\" y=\"" << py 
                 << "\" font-family=\"Verdana\" font-size=\"14\" text-anchor=\"end\" alignment-baseline=\"middle\" fill=\"black\">"
                 << std::fixed << std::setprecision(2) << y << "</text>\n";
            file << "<line x1=\"" << MARGIN << "\" y1=\"" << py << "\" x2=\"" << IMG_WIDTH - MARGIN << "\" y2=\"" << py << "\"/>\n";
        }
        file << "</g>\n";
        
        // Ramka
        file << "<rect x=\"" << MARGIN << "\" y=\"" << MARGIN << "\" width=\"" << IMG_WIDTH - 2*MARGIN 
             << "\" height=\"" << IMG_HEIGHT - 2*MARGIN << "\" fill=\"none\" stroke=\"black\" stroke-width=\"2\"/>\n";
    }

    void drawSeries(const Eigen::VectorXd& u, double h, const std::string& color) {
        if (!file.is_open() || u.size() < 2) return;
        
        file << "<polyline points=\"";
        for (int i = 0; i < u.size(); ++i) {
            file << mapX(i * h) << "," << mapY(u(i)) << " ";
        }
        file << "\" fill=\"none\" stroke=\"" << color << "\" stroke-width=\"3\" />\n";
        
        for (int i = 0; i < u.size(); ++i) {
             file << "<circle cx=\"" << mapX(i*h) << "\" cy=\"" << mapY(u(i)) << "\" r=\"4\" fill=\"red\" />\n";
        }
    }
};

