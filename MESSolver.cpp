#include <cstdio>
#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>
#include <Eigen>
#include "SimpleSVG.h" 

using namespace std;
using namespace Eigen;



// Do całkowania z użyciem kwadratury Gaussa-Legendra
const int GAUSS_POINTS_COUNT = 2; 
struct GaussPoint { double xi; double weight; };
const vector<GaussPoint> GAUSS_POINTS = { {-1.0 / sqrt(3.0), 1.0}, { 1.0 / sqrt(3.0), 1.0} };

// elementy skończone -> funkcje namiotowe
double e(int i, double x, double h) { 
    if (x < h * (i - 1) || x > h * (i + 1)) return 0.0;
    if (x < h * i) return x / h - i + 1.0;
    return -x / h + i + 1.0;
}
double de(int i, double x, double h) { 
    if (x < h * (i - 1) || x > h * (i + 1)) return 0.0;
    if (x < h * i) return 1.0 / h;
    return -1.0 / h;
}

// Całkowanie numeryczne
template<typename F> double integrate_gauss(double a, double b, F f) {
    if (a >= b) return 0.0;
    double h_local = b - a;
    double integral = 0.0;
    for (const auto& gp : GAUSS_POINTS) {
        double x = (a + b) / 2.0 + (h_local / 2.0) * gp.xi;
        integral += gp.weight * f(x); 
    }
    return (h_local / 2.0) * integral;
}

// Definicja macierzy B - lewa strona równania
double B_ij(int i, int j, double h, const VectorXd& x_nodes, int N) {
    if (abs(i - j) > 1) return 0.0;

    double val = 0.0;
    int last_node = N - 1;

    auto integrand_B = [&](double x) {
        return de(i,x,h)*de(j,x,h) - e(i,x,h)*e(j,x,h);
    };

    if (i == j) {
        if (i > 0)
            val += integrate_gauss(x_nodes(i-1), x_nodes(i), integrand_B);
        if (i < last_node)
            val += integrate_gauss(x_nodes(i), x_nodes(i+1), integrand_B);
    }
    else {
        int e_idx = min(i, j);
        val += integrate_gauss(x_nodes(e_idx), x_nodes(e_idx+1), integrand_B);
    }

    // Warunek brzegowy Robina: -u(2)v(2)
    if (i == last_node && j == last_node) {
        val -= e(last_node, 2.0, h) * e(last_node, 2.0, h);    }

    return val;
}

// Definicja wektora L - prawa strona równania
double L_i(int i, double h, const VectorXd& x_nodes, int N) {
    double val = 0.0;
    int last_node = N - 1;

    auto integrand_L = [&](double x) {
        return sin(x) * e(i, x, h);
    };

    if (i > 0)
        val += integrate_gauss(x_nodes(i-1), x_nodes(i), integrand_L);
    if (i < last_node)
        val += integrate_gauss(x_nodes(i), x_nodes(i+1), integrand_L);

    // Warunek brzegowy Robina: -5 v(2)
    if (i == last_node) {
        val += 5 * e(last_node, 2.0, h);
    }

    return val;
}


// --- GŁÓWNA FUNKCJA MAIN ---
int main(int argc, char* argv[]) {
    // 1. Odczyt parametrów i inicjalizacja
    int n = 0;
    if (argc < 2) {
        cout << "Nie podano argumentu liczby elementów n." << endl << "Przyjmuję default n = 10" << endl;
        n = 10;
    }
    else 
    {
      n = atoi(argv[1]); 
      if (n <= 0) {
          cerr << "Liczba elementów (n) musi być dodatnia." << endl;
          return 1;
      }
    }
    // Parametry siatki
    const int N = n + 1;        
    const double h = 2.0 / n;   
    const int first_node = 0;   
    const int last_node = N - 1; 
    const int n_free = N - 1;   

    // 2. Konstrukcja macierzy w celu rozwiązania B*U=L        

    // Inicjalizacja Macierzy i Wektora 
    MatrixXd B_global = MatrixXd::Zero(N, N);
    VectorXd L_global = VectorXd::Zero(N);
    VectorXd x_nodes = VectorXd::LinSpaced(N, 0.0, 2.0);
    // Macierz B 
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            B_global(i, j) = B_ij(i, j, h, x_nodes, N);
        }
    }

    // Wektor L
    for (int i = 0; i < N; ++i) {
        L_global(i) = L_i(i, h, x_nodes, N);
    }

    // 3. Redukcja układu - narzucenie warunku Dirichleta w x = 0
  
    // Wektory L oraz U będą o 1 krótsze (bo 1 równanie jest już rozwiązane)
    // Podobnie macierz B będzie mniejsza.
    MatrixXd B_reduced = B_global.block(1, 1, n_free, n_free);
    VectorXd L_modified = L_global.tail(n_free); 

    for (int i = 0; i < n_free; ++i) {
        L_modified(i) -= B_global(i + 1, first_node);
    }

    // 4. Rozwiązanie układu z użyciem biblioteki Eigen
    
    VectorXd U_free = B_reduced.fullPivLu().solve(L_modified);

    // 5. Dołączenie "zredukowanego" równania do wyniku
    
    VectorXd U(N);
    U(first_node) = 1; 
    U.tail(n_free) = U_free;       

    // 6. Wyniki i wizualizacja
    
    cout << fixed << setprecision(4);
    cout << "----------Macierz B----------" << endl;
    cout << B_global << endl;
    cout << "\n----------Macierz L----------" << endl;
    cout << L_global.transpose() << endl;
    cout << "\n----------x (Współrzędne węzłów)----------" << endl;
    cout << x_nodes.transpose() << endl;
    cout << "\n----------y (Rozwiązanie U)----------" << endl;
    cout << U.transpose() << endl;
    cout << "\n# x\t\tu(x)" << endl;
    cout << setprecision(10);
    for (int i = 0; i < U.size(); ++i) {
        cout << x_nodes(i) << "\t" << U(i) << endl;
    }
    
    // Wizualizacja SVG
    double y_min = U.minCoeff();
    double y_max = U.maxCoeff();
    double padding = (y_max - y_min) * 0.1;
    if (padding < 0.05) padding = 0.5;

    SimpleSVG svg_plot("wykres.svg", 
                       "Rozwiązanie MES dla wibracji akustycznych (n=" + to_string(n) + ")",
                       0.0, 2.0, 
                       y_min - padding, y_max + padding);
                       
    svg_plot.drawSeries(U, h, "blue");
    
    cout << "Wykres rozwiązania zapisano do pliku: wykres.svg\n";

    return 0;
}
