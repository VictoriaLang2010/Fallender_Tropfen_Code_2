#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <fstream>

using namespace std;

void openDatensatz() {								// Funktion zum Öffnen des Datensatzes (noch nicht fertig)
	ifstream leseDaten("Fallender_Tropfen/0");
	vector<double> uk;
	vector<int> d;
	vector<int> pos;
	vector<int> c;
	vector<int> ug;


}
void openConfig() {									// Funktion zum Öffnen der Config Datei
	ifstream leseConfig("config.txt");
	string line;
	if (leseConfig.is_open()) {
		while (getline(leseConfig, line)) {			// liest den Text der Config Datei ein
			if (line.find("//") == 0) {				// Ignoriert Kommentarzeilen in der Config Datei 
				continue;
			}
			else {
				cout << line << endl;				// Gibt den Inhalt der Config Datei an die Konsole aus
			}
		} leseConfig.close();
	}
	else {											//Überprüfung und Fehlernachricht, falls die Datei nicht geöffnet werden konnte
		cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
	}
}




int main() {

	openConfig();
}