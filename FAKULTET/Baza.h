#pragma once
#include <iostream>
#include <string>
#include <vector>
#include "sqlite3.h"
#include "StmtPtr.h"
using namespace std;
struct Student {
	int ID;
	string ImePrezime;
	string DatumRodjenja;
	string BrojIndexa;
	int Godina;
};
struct Predmet {
	int ID;
	string Naziv;
	string Profesor;
	int ECTS;
	int Godina;
};
struct Prijava {
	int ID;
	string ImePrezimeStudenta;
	string BrojIndexa;
	int Godina;
	string NazivPredmeta;
	string ImePrezimeProfesora;
	int ECTS;
	string DatumPrijave;
	string DatumPolaganja;
};
struct Ispit {
	int ID;
	string ImePrezime;
	string BrIndexa;
	string Predmet;
	string DatumPolaganja;
	int Ocjena;
};
class Baza {
	sqlite3* db;
public:
	Baza(string PutanjaBaze="Fakultet.db");
	~Baza();
	void IzvrsiUpit(string sql, string PorukaGreske);
	void KreirajTabelu();
	int KreirajStudenta(string PrezimeIme, string DatumRodjenja, string Index, int GKP);
	int BrojStudenata();
	int UkloniStudenta(string Index);
	void PrikaziStudenteSaOdredjeneGodine(int GKP);
	vector<Student>UzmiSveStudenteSaOdredjeneGodine(int godina);
	int KreirajPredmet(string Naziv, string PredmetniProfesor, int ECTS, int GKPP);
	int BrojPredmeta();
	int UkloniPredmet(string Naziv);
	void PrikaziPredmeteSaOdredjeneGodine(int GKPP);
	vector<Predmet>UzmiSvePredmeteSaOdredjeneGodine(int godina);
	int DodajPrijavu(string Student, string Predmet, string DatumPrijave, string DatumPolaganja);
	int BrojPrijava();
	bool UkloniPrijavu(string Student, string Predmet);
	void PrikaziPrijaveZaOdredjenuGodinu(int godina);
	vector<Prijava>UzmiSvePrijaveZaOdredjenuGodinu(int godina);
	vector<Prijava>UzmiMojePrijave(int StudentID);
	void UnesiOcjenu(int PrijavaID, int Ocjena);
	void UnesiRezultateIspita1(vector<pair<int, int>>Rezultati);
	void UnesiRezultateIspita(string Predmet,string DatumPolaganja);
	void ObrisiIspit(string Predmet,string DatumPolaganja);
	void PrikaziRezultateZaTrazenoPolaganje(string Predmet,string DatumPolaganja);
	vector<Ispit>UzmiSveIspite();
	vector<Ispit>UzmiMojeIspite(int StudentID);
	int BrojIspita();
	void DodajKorisnika(string UserName, string PassWordHash);
	string UzmiHash(string UserName);
	bool PostaviUlogu(string UserName, string Uloga);
	string UzmiUlogu(string UserName);
	int BrojAdmina(string admin);
	bool PoveziStudentaSaRacunom(string username, string brIndexa);
	int UzmiStudentID(string username);
	int StudentPostoji(string brIndexa);
	bool StudentImaRacun(int StudentID);
	string UzmiIndexStudenta(int StudentID);
	bool RastaviVezuStudenta(string UserName);
	int UzmiGodinuPredmeta(string Naziv);
	int UzmiGodinuStudenta(string Index);
};