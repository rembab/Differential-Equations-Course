Program został napisany w języku C++.
Wyprowadzenie formy słabej znajduje się w pliku 'Forma Wariacyjna.pdf'

Program działa w konsoli. Należy wywołać go z argumentem liczbowym, na przykład:

./main 12

rozwiąże równanie MES dla 12 elementów. W przypadku braku argumentu n = 10.

Wynik w postaci par x - u(x) zostanie wypisany w konsoli.
Dodatkowo do pliku wykres.svg (otwieralnego w dowolnej przeglądarce) zapisany zostanie wykres rozwiązania.

Do szybkiego obliczania wyniku układu równań została użyta biblioteka Eigen. 
Pliki nagłówkowe biblioteki znajdują się w archiwum. 
Aby skompilować program należy użyć np. komendy:

g++ MESSolver.cpp SimpleSVG.h -o main -I ./eigen-5.0.0/Eigen
