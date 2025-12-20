#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <fstream>
#include <sstream>
#include <filesystem>

using namespace std;
namespace fs = filesystem;

//-----------------------------------------------------------------struct für x,y,z Koordinaten----------------------------------------------------------

struct vec											
{
	double x, y, z;

	vec operator+(const vec& v) const {																		// overload von Operatoren für die Berechnungen
		return { x + v.x , y + v.y, z + v.z };
	}

	vec operator-(const vec& v) const {
		return { x - v.x, y - v.y, z - v.z };
	}

	vec operator*(double s) const {
		return { x * s, y * s, z * s };
	}
	
	double betrag() const {
			return sqrt(x * x + y * y + z * z);
		}
};

vec operator*(double s, const vec& v) {
	return { s * v.x, s * v.y, s * v.z };
}

//-----------------------------------------------------------------Klasse für Config Datei----------------------------------------------------------


class Config {

	string pfad;
	double rho_c, rho_p, dyn_vis;
	bool entwickv;
	vec g;

public:
	void configdatei() {													// Funktion Zum Einlesen der Daten aus der Config Datei																		
		ifstream leseConfig("Config.txt");
		if (leseConfig.is_open()) {
			string s;
			while (getline(leseConfig, s)) {
				size_t spos = s.find('=');									// sucht im Config-Text string nach einem '=' , size_t kann die Maximale Größe eines Objekts speichern 

				if (spos == string::npos) {									// falls keine '=' gefunden wurden, wird fortgefahren
					continue;
				}
				string var = s.substr(0, spos);								// hier werden "substrings" des Config_Text strings erzeugt, der string var(variable) speichert alles for einem '=' und der string wer(wert) alles nach dem '='
				string wer = s.substr(spos + 1);

				if (var == "Pfad") {										// Daten der Config Datei werden den entsprechenden Variablen zugeordnet
					pfad = wer;
				}
				if (var == "Entwicklerversion") {
					entwickv = stoi(wer);									
				}
				if (var == "rho_c") {
					rho_c = stod(wer);
				}
				if (var == "rho_p") {
					rho_p = stod(wer);
				}
				if (var == "dyn_vis") {
					dyn_vis = stod(wer);
				}
				if (var == "g") {
					stringstream ss(wer);									
					ss >> g.x >> g.y >> g.z;								


				}
			}

			leseConfig.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;						
		}
	}

//-----------------------------------------------------------------Getter für Config-Werte----------------------------------------------------------

	const string& getPfad() const { return pfad; }
	double getRhoC() const { return rho_c; }
	double getRhoP() const { return rho_p; }
	double getDynVis() const { return dyn_vis; }
	bool getEntwickV() const { return entwickv; }
	vec getG() const { return g; }

};

//-----------------------------------------------------------------Klasse für Gasphasen-Gitter----------------------------------------------------------

class Gasphase {


	int groesse;														
	vector<vec> c;
	vector<vec> gu;
	int y_zellen;
	double dx, dy, dz, xmax, xmin, ymax, ymin, zmax, zmin;

public:
	void datensatz_Gasphase(const string& pfad) {

		//------------------------------------------------C (Zellmittelpunkte des Gitters)--------------------------------------------------------------------

		ifstream leseDaten_C(pfad + "/0/C");
		if (leseDaten_C.is_open()) {
			string s;
			bool exis = false;

			while (getline(leseDaten_C, s)) {
				if (s.find("internalField") != string::npos) {													// InternalField wird hier als Anhaltspunkt verwendet um die Daten in der Datei zu finden, falls InternalField nicht gefunden werden kann, wird der Rest nicht ausgeführt
					exis = true;
					break;
				}
			}
			if (exis) {
				while (getline(leseDaten_C, s)) {
					if (s.empty()) continue;
					groesse = stoi(s);																			// Die Größe des Gitters wird eingelesen
					break;
				}

				getline(leseDaten_C, s);

				c.resize(groesse);																				// Der Vektor für die Zellmittelpunkte wird entsprechend angepasst
				for (int i = 0; i < groesse; i++) {
					if (!getline(leseDaten_C, s)) break;														// Gitter wird eingelesen indem zunächst:
					size_t spos_l = s.find('(');																// Die linke Klammer jeder Zeile gefunden wird
					size_t spos_r = s.find(')', spos_l + 1);													// sucht die nächste rechte Klammer, nach der linken Klammer

					if (spos_l == string::npos || spos_r == string::npos) continue;
					string wer = s.substr(spos_l + 1, spos_r - (spos_l + 1));									// der string für den Wert speichert das Innere zwischen den beiden Klammern ab
					stringstream ss(wer);
					ss >> c[i].x >> c[i].y >> c[i].z;
				}
			}
			leseDaten_C.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
		}

		//-------------------------------------------------------------U (Zellgeschwindigkeiten des Gitters)---------------------------------------------------------

		ifstream leseDaten_U(pfad + "/0/U");																			// Ablauf siehe C (Zellmittelpunkte des Gitters)
		if (leseDaten_U.is_open()) {
			string s;
			bool exis = false;

			while (getline(leseDaten_U, s)) {
				if (s.find("internalField") != string::npos) {
					exis = true;
					break;
				}
			}

			if (exis) {
				while (getline(leseDaten_U, s)) {
					if (s.empty()) continue;
					groesse = stoi(s);
					break;
				}

				getline(leseDaten_U, s);

				gu.resize(groesse);

				for (int i = 0; i < groesse; i++) {
					if (!getline(leseDaten_U, s)) break;
					size_t spos_l = s.find('(');
					size_t spos_r = s.find(')', spos_l + 1);


					if (spos_l == string::npos || spos_r == string::npos) continue;
					string wer = s.substr(spos_l + 1, spos_r - (spos_l + 1));
					stringstream ss(wer);
					ss >> gu[i].x >> gu[i].y >> gu[i].z;
				}
			}
			leseDaten_U.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
		}
	}

	void gitter_geometrie() {
		double startX = c[0].x;

		for (size_t i = 1; i < c.size(); i++) {															// y-Abstand zwischen zwei benachbarten Zellen bestimmen
			if (c[i].x == startX) {
				y_zellen = i;
				break;
			}
		}

		dx = fabs(c[0].x - c[1].x);																		// x,y und z Größe jeder Zelle
		dy = fabs(c[0].y - c[y_zellen].y);
		dz = fabs(c[0].z * 2.0);

		xmin = c[0].x - (dx * 0.5);
		xmax = c.back().x + (dx * 0.5);

		ymin = c[0].y - (dy * 0.5);
		ymax = c.back().y + (dy * 0.5);

		zmin = c[0].z - (dz * 0.5);
		zmax = c[0].z + (dz * 0.5);
	}

	const vector<vec>& getC() const { return c; }
	const vector<vec>& getU() const { return gu; }
	int getY_Zellen() const { return y_zellen; }
	double getdx() const { return dx; }
	double getdy() const { return dy; }
	double getdz() const { return dz; }
	double getXmax() const { return xmax; }
	double getXmin() const { return xmin; }
	double getYmax() const { return ymax; }
	double getYmin() const { return ymin; }
	double getZmax() const { return zmax; }
	double getZmin() const { return zmin; }

};

class Partikel {

	vec pos;
	int hostid;
	vec tu;
	vec tu_alt;
	double durch;
	double dt = 0.5;													// Nur für fallender Tropfen!!
	bool auswertungsebene_erreicht = false;

public:

	void datensatz_Partikel(const string& pfad) {

	//------------------------------------------------------------------------d (Tropfendurchmesser)------------------------------------------------------------------

	ifstream leseDaten_d(pfad + "/0/lagrangian/kinematicCloud/d");
	if (leseDaten_d.is_open()) {
		string s;
		while (getline(leseDaten_d, s)) {
			size_t spos = s.find('(');																// Abgeleitet von der Struktur der FOAMs-Datei befindet sich der Durchmesser in der ersten Zeile nach der ersten '('
			if (spos != string::npos) {
				getline(leseDaten_d, s);
				durch = stod(s);
			}
		}
		leseDaten_d.close();
	}
	else {
		cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
	}

	//-----------------------------------------------------------------pos (Position des Tropfens + die ZellID)-------------------------------------------------------------

	ifstream leseDaten_pos(pfad + "/0/lagrangian/kinematicCloud/positions");
	if (leseDaten_pos.is_open()) {
		string s;
		while (getline(leseDaten_pos, s)) {
			size_t spos_l = s.find('(');
			size_t spos_r = s.find(')', spos_l + 1);
			if (spos_l == string::npos || spos_r == string::npos) continue;
			string wer_innen = s.substr(spos_l + 1, spos_r - (spos_l + 1));
			stringstream ss(wer_innen);																		// die Position befindet sich innerhalb der Klammern und die HostID außerhalb und wird entsprechend eingelesen
			ss >> pos.x >> pos.y >> pos.z;
			string wer_aussen = s.substr(spos_r + 1);
			hostid = stoi(wer_aussen);

			break;
		}
		leseDaten_pos.close();
	}
	else {
		cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
	}

	//------------------------------------------------u (Tropfengeschwindigkeit)-------------------------------------------------

	ifstream leseDaten_u(pfad + "/0/lagrangian/kinematicCloud/U");
	if (leseDaten_u.is_open()) {
		string s;
		while (getline(leseDaten_u, s)) {
			size_t spos_l = s.find('(');
			size_t spos_r = s.find(')', spos_l + 1);
			if (spos_l == string::npos || spos_r == string::npos) continue;
			string wer = s.substr(spos_l + 1, spos_r - (spos_l + 1));
			stringstream ss(wer);
			ss >> tu.x >> tu.y >> tu.z;

			break;
		}
		leseDaten_u.close();
	}
	else {
		cerr << "ERROR! Datei konnte nicht geöffnet werden" << endl;
	}
}

//-----------------------------------------------------------------Funktion zum ermitteln der ZellID----------------------------------------------------------

	void ermittleHostID(const Gasphase& gas) {

		const vector<vec>& c = gas.getC();
		int y_zellen = gas.getY_Zellen();
		double dx = gas.getdx();
		double dy = gas.getdy();
		double dz = gas.getdz();
		double xmax = gas.getXmax();
		double xmin = gas.getXmin();
		double ymax = gas.getYmax();
		double ymin = gas.getYmin(); 
		double zmax = gas.getZmax();
		double zmin = gas.getZmin();



		if (pos.x < xmin || pos.x > xmax || pos.y < ymin || pos.y > ymax || pos.z < zmin || pos.z > zmax) {										// Prüft ob Tropfen die Auswertungsebene erreicht hat
			auswertungsebene_erreicht = true;

			if (pos.x < xmin) pos.x = xmin;
			if (pos.x > xmax) pos.x = xmax;
			if (pos.y < ymin) pos.y = ymin;
			if (pos.y > ymax) pos.y = ymax;
			if (pos.z < zmin) pos.z = zmin;
			if (pos.z > zmax) pos.z = zmax;
			tu = { 0.0,0.0,0.0 };

			return;
		}

		for (int i = 0; i < (int)c.size(); i++) {
			double xL = c[i].x - (dx * 0.5);
			double xR = c[i].x + (dx * 0.5);

			double yL = c[i].y - (dy * 0.5);
			double yR = c[i].y + (dy * 0.5);

			double zL = c[i].z - (dz * 0.5);
			double zR = c[i].z + (dz * 0.5);


			if (pos.x > xL && pos.x < xR && pos.y > yL && pos.y < yR && pos.z > zL && pos.z < zR) {												// Vergleicht Tropfen Position mit Gitterkoordinaten
				hostid = i;
				return;
			}
			else if (pos.x == xR && pos.x != xmax) {
				hostid = i + 1;
				return;
			}
			else if (pos.y == yR && pos.y != ymax) {
				hostid = i + y_zellen;
				return;
			}
			

			}
		}
//-----------------------------------------------------------------Berechnung der neuen Geschwindigkeit----------------------------------------------------------


	void impulsbilanz(const Config& cfg, const Gasphase& gas) {


		if (auswertungsebene_erreicht) {
			return;
		}

		const vector<vec>& gu = gas.getU();

		if (hostid < 0 || hostid >= (int)gu.size()) {
			cerr << "ERROR! ungueltige hostid" << endl;
			return;
		}
		vec uc = gu[hostid];
		vec diff_u1 = tu - uc;
		double u1_bet = diff_u1.betrag();
		if (u1_bet < 1e-12) u1_bet = 1e-12;																

		double rho_c = cfg.getRhoC();
		double rho_p = cfg.getRhoP();
		double dyn_vis = cfg.getDynVis();
		vec g = cfg.getG();

		double re = (rho_c * u1_bet * durch) / dyn_vis;
		if (re < 1e-12) re = 1e-12;																		

		double expo = 2.0 / 3.0;
		double re_safe = fabs(re);
		double c_w = (24.0 / re_safe) * (1.0 + (1.0 / 6.0) * pow(re_safe, expo));

		vec diff_u2 = uc - tu;

		double tau = (3.0 * dyn_vis * re_safe * c_w) / (4.0 * rho_p * pow(durch, 2));
		double dt_tau = dt * tau;

		vec tu_n1 = tu + (diff_u2 * tau + g * (1.0 - rho_c / rho_p)) * ((dt) / (1.0 + dt_tau));
		tu_alt = tu;
		tu = tu_n1;
	}

	//-----------------------------------------------------------------Berechnung des neuen Standortes----------------------------------------------------------

	void ortsbilanz() {

		if (auswertungsebene_erreicht) {
			return;
		}
		vec pos_n1 = pos + tu * dt;
		pos = pos_n1;
	}

	//-----------------------------------------------------------------Einfügen der pos, d und u des Tropfens in die entsprechenden Zeitordner----------------------------------------------------------

	void datensatz_bearbeiten(double ti, const string& pfad ) {

		string t_s;

		if (ti == (int)ti) {
			t_s = to_string((int)ti);
		}
		else {
			ostringstream oss;
			oss.setf(ios::fixed);
			oss.precision(1);
			oss << ti;
			t_s = oss.str();
		}
		
		string ordner = pfad + "/" + t_s + "/lagrangian/kinematicCloud";
		fs::create_directories(ordner);

		string uPfad = ordner + "/U";
		ofstream u(uPfad);

		if (u.is_open()) {

			u << R"(/*--------------------------------*- C++ -*----------------------------------*\
| =========                 |                                                 |
| \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox           |
|  \\    /   O peration     | Version:  2412                                  |
|   \\  /    A nd           | Website:  www.openfoam.com                      |
|    \\/     M anipulation  |                                                 |
\*---------------------------------------------------------------------------*/
FoamFile
{
    version     2.0;
    format      ascii;
    arch        "LSB;label=32;scalar=64";
    class       vectorField;
    location    ")" << t_s << R"(/lagrangian/kinematicCloud";
    object      U;
}	
// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

1
(
()" << tu.x << " " << tu.y << " " << tu.z << ")" << endl;
u << ")" << endl;
u << R"(
// ************************************************************************* //)";
				

			u.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht erstellt werden" << endl;
		}

		string posPfad = ordner + "/positions";

		ofstream positions(posPfad);

		if (positions.is_open()) {

			positions << R"(/*--------------------------------*- C++ -*----------------------------------*\
| =========                 |                                                 |
| \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox           |
|  \\    /   O peration     | Version:  2412                                  |
|   \\  /    A nd           | Website:  www.openfoam.com                      |
|    \\/     M anipulation  |                                                 |
\*---------------------------------------------------------------------------*/
FoamFile
{
    version     2.0;
    format      ascii;
    arch        "LSB;label=32;scalar=64";
    class       Cloud<basicKinematicCollidingParcel>;
    location    ")" << t_s << R"(/lagrangian/kinematicCloud";
    object      positions;
}
// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

1
(
)";
positions << "(" << pos.x << " " << pos.y << " " << pos.z << ") " << hostid << endl;
positions << R"()


// ************************************************************************* //)";

			positions.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht erstellt werden" << endl;
		}

		string dPfad = ordner + "/d";

		ofstream d(dPfad);

		if (d.is_open()) {

			d << R"(/*--------------------------------*- C++ -*----------------------------------*\
| =========                 |                                                 |
| \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox           |
|  \\    /   O peration     | Version:  2412                                  |
|   \\  /    A nd           | Website:  www.openfoam.com                      |
|    \\/     M anipulation  |                                                 |
\*---------------------------------------------------------------------------*/
FoamFile
{
    version     2.0;
    format      ascii;
    arch        "LSB;label=32;scalar=64";
    class       scalarField;
    location    ")" << t_s << R"(/lagrangian/kinematicCloud";
    object      d;
}
// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

1
(
)";
d << durch << endl;
d << R"()

// ************************************************************************* //)";


		d.close();
		}
		else {
			cerr << "ERROR! Datei konnte nicht erstellt werden" << endl;
		}

	}

	vec getPos() const { return pos; }
	vec getTU() const { return tu; }
	vec getTU_alt() const { return tu_alt; }
	double getD() const { return durch; }
	int getHostID() const { return hostid; }
	bool getAuswertung() const { return auswertungsebene_erreicht; }

};



//------------------------------------------------------------Ausgabe--------------------------------------------------------------------------

void ausgabe(const Config& cfg, const Gasphase& gas, const Partikel& p) {																				
	
	if (cfg.getEntwickV()) {

		cout << "Ausgabe aller Variablen-Werte: " << endl;
		cout << "Aktueller Pfad: " << cfg.getPfad() << endl;
		cout << "Dichte der Gasphase: " << cfg.getRhoC() << endl;
		cout << "Dichte der Tropfen: " << cfg.getRhoP() << endl;
		cout << "Dynamische Viskositaet: " << cfg.getDynVis() << endl;
		
		vec g = cfg.getG();
		cout << "Gravitation: " << "(" << g.x << " " << g.y << " " << g.z << ")" << endl;
		
		const vector<vec>& c = gas.getC();
		const vector<vec>& gu = gas.getU();
		
		cout << "Zellmittelpunkte der Gasgitters: " << endl;

		for (size_t i = 0; i < c.size(); i++) {
			cout << "(" << c[i].x << " " << c[i].y << " " << c[i].z << ")" << endl;
		}
		cout << "Gasgeschwindigkeiten: " << endl;

		for (size_t i = 0; i < gu.size(); i++) {
		cout << "(" << gu[i].x << " " << gu[i].y << " " << gu[i].z << ")" << endl;
		}

	
	} else {
		cout << "Alles wurde erfolgreich eingelesen" << endl;
	}
}

//-----------------------------------------------------------------------Main Programm------------------------------------------------------------------

int main() {																						

	Config cfg;
	cfg.configdatei();

	Gasphase gas;
	gas.datensatz_Gasphase(cfg.getPfad());
	gas.gitter_geometrie();

	Partikel p;
	p.datensatz_Partikel(cfg.getPfad());

	double t = 0.5;

	bool auswertungs_schon_gemacht = false;

	while (t <= 11.0) {
		
		p.ermittleHostID(gas);
		p.ortsbilanz();
		p.impulsbilanz(cfg, gas);
		p.ermittleHostID(gas);
		p.datensatz_bearbeiten(t, cfg.getPfad());

		if (cfg.getEntwickV()) {

			vec pos = p.getPos();
			vec tu = p.getTU();

			cout << "Zeitschritt: " << t << endl;
			cout << "Aktuelle Tropfenposition: " << "(" << pos.x << " " << pos.y << " " << pos.z << ")" << endl;
			cout << "Und aktueller Zellindex: " << p.getHostID() << endl;
			cout << "Aktuelle Tropfengeschwindigkeit: " << "(" << tu.x << " " << tu.y << " " << tu.z << ")" << endl;
			cout << "Tropfendurchmesser: " << p.getD() << endl;
			cout << " " << endl;
		}

		if (p.getAuswertung() && !auswertungs_schon_gemacht) {
			cout << "Auswertungsebene wurde beim Zeitschritt: " << t << " erreicht" << endl;

			vec tu_alt = p.getTU_alt();
			cout << "die Endgeschwindigkeit betraegt: (" << tu_alt.x << " " << tu_alt.y << " " << tu_alt.z << ")" << endl;
			cout << " " << endl;
			auswertungs_schon_gemacht = true;
		}

		t += 0.5;

	}
	ausgabe(cfg, gas, p);

	return 0;
	
}