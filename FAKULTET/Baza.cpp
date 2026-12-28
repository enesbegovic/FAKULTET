#include <iostream>
#include <string>
#include <stdexcept>
#include "Baza.h"
using namespace std;
Baza::Baza(string PutanjaBaze) {
	sqlite3_open(PutanjaBaze.c_str(), &db);
	sqlite3_exec(db, "PRAGMA foreign_keys=ON;", nullptr, nullptr, nullptr);
}
Baza::~Baza() {
	sqlite3_close(db);
}
bool Baza::IzvrsiUpit(string sql, string PorukaGreske) {
	char* errMsg = nullptr;
	int rc = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, &errMsg);
	if (rc != SQLITE_OK) {
		cout << PorukaGreske << ": " << errMsg << endl;
		sqlite3_free(errMsg);
		return false;
	}
	return true;
}
void Baza::KreirajTabelu() {
	string KreirajStudente =
		"CREATE TABLE IF NOT EXISTS Studenti("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"PrezimeIme TEXT NOT NULL,"
		"DatumRodjenja TEXT NOT NULL,"
		"[Index] TEXT NOT NULL UNIQUE,"
		"GodinaStudija INTEGER NOT NULL CHECK(GodinaStudija BETWEEN 1 AND 5));";
	IzvrsiUpit(KreirajStudente,"GRESKA PRI KREIRANJU TABELE STUDENTI");

	string KreirajPredmete =
		"CREATE TABLE IF NOT EXISTS Predmeti("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"Naziv TEXT NOT NULL UNIQUE,"
		"PredmetniProfesor TEXT NOT NULL,"
		"ECTSBodovi INTEGER NOT NULL,"
		"GodinaKojojPredmetPripada INTEGER  NOT NULL CHECK(GodinaKojojPredmetPripada BETWEEN 1 AND 5));";
	IzvrsiUpit(KreirajPredmete,"GRESKA PRI KREIRANJU TABELE PREDMETI");
	
	string KreirajPrijave =
		"CREATE TABLE IF NOT EXISTS Prijave("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"StudentID INTEGER NOT NULL,"
		"PredmetID INTEGER NOT NULL,"
		"DatumPrijave TEXT NOT NULL,"
		"DatumPolaganja TEXT NOT NULL,"
		"FOREIGN KEY (StudentID) REFERENCES Studenti(ID) ON DELETE RESTRICT,"
		"FOREIGN KEY (PredmetID) REFERENCES Predmeti(ID) ON DELETE RESTRICT);";
	IzvrsiUpit(KreirajPrijave,"GRESKA PRI KREIRANJU TABELE PRIJAVE");

	string KreirajIspite =
		"CREATE TABLE IF NOT EXISTS Ispiti("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"PrijavaID INTEGER NOT NULL UNIQUE,"
		"Ocjena INTEGER NOT NULL CHECK(Ocjena BETWEEN 5 AND 10),"
		"FOREIGN KEY (PrijavaID) REFERENCES Prijave(ID) ON DELETE RESTRICT);";
	IzvrsiUpit(KreirajIspite,"GRESKA PRI KREIRANJU TABELE ISPITI");

	string KreirajKorisnika =
		"CREATE TABLE IF NOT EXISTS Korisnici("
		"ID INTEGER PRIMARY KEY AUTOINCREMENT,"
		"UserName TEXT NOT NULL UNIQUE,"
		"PassWordHash TEXT NOT NULL,"
		"Uloga TEXT NOT NULL DEFAULT 'korisnik',"
		"StudentID INTEGER UNIQUE REFERENCES Studenti(ID));";
	IzvrsiUpit(KreirajKorisnika, "GRESKA PRI KREIRANJU TABELE KORISNICI");
}
int Baza::KreirajStudenta(string PrezimeIme, string DatumRodjenja, string Index, int GKP) {
	sqlite3_stmt* rawStmtProvjera;
	int count = 0;
	string Provjera =
		"SELECT COUNT (*) FROM Studenti WHERE [Index]=?;";
	int rc = sqlite3_prepare_v2(db, Provjera.c_str(), -1, &rawStmtProvjera, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmtProvjera(rawStmtProvjera);
	sqlite3_bind_text(stmtProvjera.get(), 1, Index.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjera.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmtProvjera.get(), 0);
	}
	if (count > 0) {
		cout << "STUDENT VEC POSTOJI!!!" << endl;
		return 0;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"INSERT INTO Studenti(PrezimeIme, DatumRodjenja, [Index], GodinaStudija) VALUES(?, ?, ?, ?);";
	int rc1 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI DODAVANJA STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, PrezimeIme.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, DatumRodjenja.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 3, Index.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt.get(), 4, GKP);
	rc1 = sqlite3_step(stmt.get());
	if (rc1 == SQLITE_CONSTRAINT) {
		return 0;
	}
	if (rc1 != SQLITE_DONE) {
		cout << "GRESKA PRI DODAVANJU STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	else {
		cout << "STUDENT USPJESNO DODAN" << endl;
		return 1;
	}
}
int Baza::UkloniStudenta(string Index) {
	sqlite3_stmt* rawStmtProvjera;
	int count = 0;
	string Provjera =
		"SELECT COUNT (*) FROM Studenti WHERE [Index]=?;";
	int rc = sqlite3_prepare_v2(db, Provjera.c_str(), -1, &rawStmtProvjera, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmtProvjera(rawStmtProvjera);
	sqlite3_bind_text(stmtProvjera.get(), 1, Index.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjera.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmtProvjera.get(), 0);
	}
	if (count == 0) {
		cout << "NE POSTOJI TRAZENI STUDENT!!!" << endl;
		return -1;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"DELETE FROM Studenti WHERE [Index]=?;";
	int rc1 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UKLANJANJA STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Index.c_str(), -1, SQLITE_TRANSIENT);
	rc1 = sqlite3_step(stmt.get());
	if (rc1 == SQLITE_CONSTRAINT) {
		cout << "GRESKA:STUDENT IMA PRIJAVE ILI JE POVEZAN SA RACUNOM,NE MOZE SE UKLONITI" << endl;
		return 0;
	}
	if (rc1 != SQLITE_DONE) {
		cout << "GRESKA PRI UKLANJANJU STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	else {
		cout << "STUDENT USPJESNO UKLONJEN" << endl;
		return 1;
	}
}
void Baza::PrikaziStudenteSaOdredjeneGodine(int GKP) {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT * FROM Studenti WHERE GodinaStudija=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PRIKAZA STUDENATA:" << sqlite3_errmsg(db) << endl;
		return;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, GKP);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		int ID = sqlite3_column_int(stmt.get(), 0);
		string Ime = (const char*)sqlite3_column_text(stmt.get(), 1);
		string Datum = (const char*)sqlite3_column_text(stmt.get(), 2);
		string Index = (const char*)sqlite3_column_text(stmt.get(), 3);
		int Godina = sqlite3_column_int(stmt.get(), 4);

		cout << "ID:" << ID << endl;
		cout << "Prezime I Ime Studenta:" << Ime << endl;
		cout << "Datum Rodjenja:" << Datum << endl;
		cout << "Broj Indexa:" << Index << endl;
		cout << "Godina Studija:" << Godina << endl;
		cout << "---" << endl;
	}
}
int Baza::BrojStudenata() {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT COUNT (*) FROM Studenti;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BROJANJA STUDENATA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	int count = 0;
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmt.get(), 0);
	}
	return count;
}
int Baza::KreirajPredmet(string Naziv, string PredmetniProfesor, int ECTS, int GKPP) {
	sqlite3_stmt* rawStmtProvjera;
	int count = 0;
	string Provjera =
		"SELECT COUNT(*) FROM Predmeti WHERE Naziv=?;";
	int rc = sqlite3_prepare_v2(db, Provjera.c_str(), -1, &rawStmtProvjera, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmtProvjera(rawStmtProvjera);
	sqlite3_bind_text(stmtProvjera.get(), 1, Naziv.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjera.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmtProvjera.get(), 0);
	}
	if (count > 0) {
		cout << "PREDMET VEC POSTOJI!!!" << endl;
		return 0;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"INSERT INTO Predmeti(Naziv, PredmetniProfesor, ECTSBodovi, GodinaKojojPredmetPripada) VALUES(?, ?, ?, ?);";
	int rc1 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI DODAVANJA PREDMETA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Naziv.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, PredmetniProfesor.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt.get(), 3, ECTS);
	sqlite3_bind_int(stmt.get(), 4, GKPP);
	rc1 = sqlite3_step(stmt.get());
	if (rc1 == SQLITE_CONSTRAINT) {
		return 0;
	}
	if (rc1 != SQLITE_DONE) {
		cout << "GRESKA PRI DODAVANJU PREDMETA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	else {
		cout << "PREDMET USPJESNO DODAN" << endl;
		return 1;
	}
}
int Baza::UkloniPredmet(string Naziv) {
	sqlite3_stmt* rawStmtProvjera;
	int count = 0;
	string Provjera =
		"SELECT COUNT (*) FROM Predmeti WHERE Naziv=?;";
	int rc = sqlite3_prepare_v2(db, Provjera.c_str(), -1, &rawStmtProvjera, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmtProvjera(rawStmtProvjera);
	sqlite3_bind_text(stmtProvjera.get(), 1, Naziv.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjera.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmtProvjera.get(), 0);
	}
	if (count == 0) {
		cout << "NE POSTOJI TRAZENI PREDMET!!!" << endl;
		return -1;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"DELETE FROM Predmeti WHERE Naziv=?;";
	int rc1 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UKLANJANJA PREDMETA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Naziv.c_str(), -1, SQLITE_TRANSIENT);
	rc1 = sqlite3_step(stmt.get());
	if (rc1 == SQLITE_CONSTRAINT) {
		cout << "PREDMET IMA PRIJAVE,NE MOZE SE UKLONITI" << endl;
		return 0;
	}
	if (rc1 != SQLITE_DONE) {
		cout << "GRESKA PRI UKLANJANU PREDMETA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	cout << "PREDMET USPJESNO UKLONJEN" << endl;
	return 1;
}
void Baza::PrikaziPredmeteSaOdredjeneGodine(int GKPP) {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT * FROM Predmeti WHERE GodinaKojojPredmetPripada=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PRIKAZA:" << sqlite3_errmsg(db) << endl;
		return;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, GKPP);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		int ID = sqlite3_column_int(stmt.get(), 0);
		string Naziv = (const char*)sqlite3_column_text(stmt.get(), 1);
		string Profesor = (const char*)sqlite3_column_text(stmt.get(), 2);
		int ECTS = sqlite3_column_int(stmt.get(), 3);
		int GKPP = sqlite3_column_int(stmt.get(), 4);

		cout << "ID:" << ID << endl;
		cout << "Naziv Predmeta:" << Naziv << endl;
		cout << "Predmeti Profesor:" << Profesor << endl;
		cout << "ECTS Bodovi:" << ECTS << endl;
		cout << "Godina Kojoj Predmet Pripada:" << GKPP << endl;
		cout << "---" << endl;
	}
}
int Baza::BrojPredmeta() {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT COUNT (*) FROM Predmeti;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BROJANJA PREDMETA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	int count = 0;
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmt.get(), 0);
	}
	return count;
}
int Baza::DodajPrijavu(string Student, string Predmet, string DatumPrijave, string DatumPolaganja) {
	sqlite3_stmt* rawStmtProvjerStudenta;
	int StudentID = 0;
	string ProvjeraStudenta =
		"SELECT ID FROM Studenti WHERE [Index]=?;";
	int rc = sqlite3_prepare_v2(db, ProvjeraStudenta.c_str(), -1, &rawStmtProvjerStudenta, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE STUDENTA:" << sqlite3_errmsg(db) << endl;
		return 0;
	}
	StmtPtr stmtProvjerStudenta(rawStmtProvjerStudenta);
	sqlite3_bind_text(stmtProvjerStudenta.get(), 1, Student.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjerStudenta.get()) == SQLITE_ROW) {
		StudentID = sqlite3_column_int(stmtProvjerStudenta.get(), 0);
	}
	

	sqlite3_stmt* rawStmtProvjeraPredmeta;
	int PredmetID = 0;
	string ProvjeraPredmeta =
		"SELECT ID FROM Predmeti WHERE Naziv=?;";
	int rc1 = sqlite3_prepare_v2(db, ProvjeraPredmeta.c_str(), -1, &rawStmtProvjeraPredmeta, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE PREDMETA:" << sqlite3_errmsg(db) << endl;
		return 0;
	}
	StmtPtr stmtProvjeraPredmeta(rawStmtProvjeraPredmeta);
	sqlite3_bind_text(stmtProvjeraPredmeta.get(), 1, Predmet.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjeraPredmeta.get()) == SQLITE_ROW) {
		PredmetID = sqlite3_column_int(stmtProvjeraPredmeta.get(), 0);
	}
	
	if (StudentID == 0 || PredmetID == 0) {
		cout << "GRESKA PRI PRIJAVLJIVANJU ISPITA-NEPOSTOJECI STUDENT-NEPOSTOJECI PREDMET!!!" << endl;
		return 0;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"INSERT INTO Prijave(StudentID, PredmetID, DatumPrijave, DatumPolaganja) VALUES(?, ?, ?, ?);";
	int rc2 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc2 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI DODAVANJA PRIJAVE:" << sqlite3_errmsg(db) << endl;
		return 0;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	sqlite3_bind_int(stmt.get(), 2, PredmetID);
	sqlite3_bind_text(stmt.get(), 3, DatumPrijave.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 4, DatumPolaganja.c_str(), -1, SQLITE_TRANSIENT);
	rc2 = sqlite3_step(stmt.get());
	if (rc2 != SQLITE_DONE) {
		cout << "GRESKA PRI DODAVANJU PRIJAVE:" << sqlite3_errmsg(db) << endl;
		return 0;
	}
	int PrijavaID = sqlite3_last_insert_rowid(db);
	cout << "PRIJAVA USPIJESNO DODANA" << endl;
	return PrijavaID;
}
bool Baza::UkloniPrijavu(string Student, string Predmet) {
	sqlite3_stmt* rawStmtProvjerStudenta;
	int StudentID = 0;
	string ProvjeraStudenta =
		"SELECT ID FROM Studenti WHERE [Index]=?;";
	int rc = sqlite3_prepare_v2(db, ProvjeraStudenta.c_str(), -1, &rawStmtProvjerStudenta, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE STUDENTA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmtProvjerStudenta(rawStmtProvjerStudenta);
	sqlite3_bind_text(stmtProvjerStudenta.get(), 1, Student.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjerStudenta.get()) == SQLITE_ROW) {
		StudentID = sqlite3_column_int(stmtProvjerStudenta.get(), 0);
	}
	

	sqlite3_stmt* rawStmtProvjeraPredmeta;
	int PredmetID = 0;
	string ProvjeraPredmeta =
		"SELECT ID FROM Predmeti WHERE Naziv=?;";
	int rc1 = sqlite3_prepare_v2(db, ProvjeraPredmeta.c_str(), -1, &rawStmtProvjeraPredmeta, nullptr);
	if (rc1 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PROVJERE PREDMETA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmtProvjeraPredmeta(rawStmtProvjeraPredmeta);
	sqlite3_bind_text(stmtProvjeraPredmeta.get(), 1, Predmet.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmtProvjeraPredmeta.get()) == SQLITE_ROW) {
		PredmetID = sqlite3_column_int(stmtProvjeraPredmeta.get(), 0);
	}
	
	if (StudentID == 0 || PredmetID == 0) {
		cout << "GRESKA PRI BRISANJU PRIJAVE-NEPOSTOJECI STUDENT-NEPOSTOJECI PREDMET!!!" << endl;
		return false;
	}
	sqlite3_stmt* rawStmt;
	string sql =
		"DELETE FROM Prijave WHERE StudentID=? AND PredmetID=?;";
	int rc2 = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc2 != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BRISANJA PRIJAVE:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	sqlite3_bind_int(stmt.get(), 2, PredmetID);
	rc2 = sqlite3_step(stmt.get());
	if (rc2 != SQLITE_DONE) {
		cout << "GRESKA PRI BRISANJU PRIJAVE:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	if (sqlite3_changes(db) == 0) {
		return false;
	}
	else {
		cout << "PRIJAVA USPIJESNO UKLONJENA" << endl;
		return true;
	}
}
void Baza::PrikaziPrijaveZaOdredjenuGodinu(int godina) {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Prijave.ID, Studenti.PrezimeIme, Studenti.[Index], Studenti.GodinaStudija, Predmeti.Naziv, Predmeti.PredmetniProfesor, Predmeti.ECTSBodovi, Prijave.DatumPrijave, Prijave.DatumPolaganja "
		"FROM Prijave "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Studenti.GodinaStudija=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PRIKAZA PRIJAVA:" << sqlite3_errmsg(db) << endl;
		return;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, godina);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		int ID = sqlite3_column_int(stmt.get(), 0);
		string Ime = (const char*)sqlite3_column_text(stmt.get(), 1);
		string Index = (const char*)sqlite3_column_text(stmt.get(), 2);
		int Godina = sqlite3_column_int(stmt.get(), 3);
		string Naziv = (const char*)sqlite3_column_text(stmt.get(), 4);
		string Profesor = (const char*)sqlite3_column_text(stmt.get(), 5);
		int ECTS = sqlite3_column_int(stmt.get(), 6);
		string DatumPrijave = (const char*)sqlite3_column_text(stmt.get(), 7);
		string DatumPolaganja = (const char*)sqlite3_column_text(stmt.get(), 8);

		cout << "Broj Prijave:" << ID << endl;
		cout << "Student:" << Ime << endl;
		cout << "Broj Indexa:" << Index << endl;
		cout << "Godina Studija:" << Godina << endl;
		cout << "Predmet:" << Naziv << endl;
		cout << "Predmetni Profesor:" << Profesor << endl;
		cout << "ECTS Bodovi:" << ECTS << endl;
		cout << "Datum Prijave:" << DatumPrijave << endl;
		cout << "Datum Ispita:" << DatumPolaganja << endl;
		cout << "---" << endl;
	}
	
}
int Baza::BrojPrijava() {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT COUNT (*) FROM Prijave;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BROJANJA PRIJAVA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	int count = 0;
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmt.get(), 0);
	}

	return count;
}
int Baza::UnesiOcjenu(int PrijavaID, int Ocjena) {
	sqlite3_stmt* rawStmt;
	string sql =
		"INSERT INTO Ispiti(PrijavaID, Ocjena) VALUES(?, ?);";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UNOSA OCJENA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, PrijavaID);
	sqlite3_bind_int(stmt.get(), 2, Ocjena);
	rc = sqlite3_step(stmt.get());
	if (rc != SQLITE_DONE) {
		cout << "GRESKA PRI UNOSU OCJENA:" << sqlite3_errmsg(db) << endl;
		int kod = sqlite3_extended_errcode(db);
		if (kod == SQLITE_CONSTRAINT_FOREIGNKEY) {
			return 0;
		}
		if (kod == SQLITE_CONSTRAINT_UNIQUE) {
			return -2;
		}
		if (kod == SQLITE_CONSTRAINT_CHECK) {
			return -3;
		}
		return -1;
	}
	return 1;
}
void Baza::UnesiRezultateIspita(string Predmet, string DatumPolaganja) {
	sqlite3_stmt* rawStmtPrijava;
	string sqlPrijava =
		"SELECT Prijave.ID, Studenti.PrezimeIme "
		"FROM Prijave "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Predmeti.Naziv=? AND Prijave.DatumPolaganja=? "
		"AND Prijave.ID NOT IN (SELECT PrijavaID FROM Ispiti);";
	int rc = sqlite3_prepare_v2(db, sqlPrijava.c_str(), -1, &rawStmtPrijava, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI:" << sqlite3_errmsg(db) << endl;
		return;
	}
	StmtPtr stmtPrijava(rawStmtPrijava);
	sqlite3_bind_text(stmtPrijava.get(), 1, Predmet.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmtPrijava.get(), 2, DatumPolaganja.c_str(), -1, SQLITE_TRANSIENT);

	
	if (!IzvrsiUpit("BEGIN TRANSACTION;", "GRESKA PRI POKRETANJU TRANSAKCIJE")) {
		return;
	}
	int brojStudenata = 0;
	while (sqlite3_step(stmtPrijava.get()) == SQLITE_ROW) {
		brojStudenata++;

		int PrijavaID = sqlite3_column_int(stmtPrijava.get(), 0);
		string Ime = (const char*)sqlite3_column_text(stmtPrijava.get(), 1);

		cout << "Student:" << Ime << endl;
		string Odgovor;
		int Ocjena = 5;
		cout << "Izasao Na Ispit(DA/NE):" << endl;
		cin >> Odgovor;
		while (Odgovor != "DA" && Odgovor != "Da" && Odgovor != "da" && Odgovor != "NE" && Odgovor != "Ne" && Odgovor != "ne") {
			cout << "Unesite DA ili NE" << endl;
			cin >> Odgovor;
		}
		if (Odgovor == "DA" || Odgovor == "Da" || Odgovor == "da") {
			cout << "Unesite Ocjenu(5-10)" << endl;
			while (!(cin >> Ocjena)) {
				cin.clear();
				cin.ignore(1000, '\n');
				cout << "Unesite broj:" << endl;
			}
		}
		if (UnesiOcjenu(PrijavaID, Ocjena) != 1) {
			IzvrsiUpit("ROLLBACK;", "GRESKA PRI ROLLBACK-u");
			cout << "REZULTATI NISU UNESENI" << endl;
			return;
		}
	}
	if (!IzvrsiUpit("COMMIT;", "GRESKA PRI COMMIT-u")) {
		IzvrsiUpit("ROLLBACK;", "GRESKA PRI ROLLBACK-u");
		return;
	}
	if (brojStudenata == 0) {
		cout << "PREDMET NE POSTOJI ILI NEMA PRIJAVLJENIH STUDENATA" << endl;
		return;
	}
	else {
		cout << "USPJESNO DODANI REZULTATI ISPITA" << endl;
	}
}
int Baza::ObrisiIspit(string Predmet,string DatumPolaganja){
	sqlite3_stmt* rawStmt;
	string sql =
		"DELETE  FROM Ispiti "
		"WHERE PrijavaID IN("
		" SELECT Prijave.ID FROM Prijave "
		" JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		" WHERE Predmeti.Naziv=? AND Prijave.DatumPolaganja=?"
		");";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BRISANJA REZULTATA ISPITA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Predmet.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, DatumPolaganja.c_str(), -1, SQLITE_TRANSIENT);
	rc = sqlite3_step(stmt.get());
	
	if (rc != SQLITE_DONE) {
		cout << "GRESKA PRI BRISANJU REZULTATA ISPITA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	if (sqlite3_changes(db) == 0) {
		cout << "NE POSTOJE TRAZENI REZULTATI ISPITA" << endl;
		return 0;
	}
	else {
		cout << "REZULTATI ISPITA USPIJENO OBRISANI" << endl;
		return 1;
	}
}
void Baza::PrikaziRezultateZaTrazenoPolaganje(string Predmet,string DatumPolaganja) {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Studenti.PrezimeIme, Studenti.[Index], Ispiti.Ocjena "
		"FROM Ispiti "
		"JOIN Prijave ON Ispiti.PrijavaID=Prijave.ID "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Predmeti.Naziv=? AND Prijave.DatumPolaganja=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI PRIKAZA REZULTATA ISPITA ZA ODREDJENU GODINU:" << sqlite3_errmsg(db) << endl;
		return;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Predmet.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, DatumPolaganja.c_str(), -1, SQLITE_TRANSIENT);
	int brojRezultata = 0;
	cout << "REZULTATI TRAZENOG ISPITA:" << endl;
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		brojRezultata++;
		string Ime = (const char*)sqlite3_column_text(stmt.get(), 0);
		string Index = (const char*)sqlite3_column_text(stmt.get(), 1);
		int Ocjena = sqlite3_column_int(stmt.get(), 2);

		cout << "Student:" << Ime << "(" << Index << ") - " << Ocjena << endl;

	}
	if (brojRezultata == 0) {
		cout << "ZA TRAZENI ISPIT NEMA REZULTATA" << endl;
	}
}
int Baza::BrojIspita() {
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT COUNT (*) FROM Ispiti;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BROJANJA ISPITA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	int count = 0;
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmt.get(), 0);
	}
	return count;
}
vector<Student>Baza::UzmiSveStudenteSaOdredjeneGodine(int godina) {
	vector<Student>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT * FROM Studenti WHERE GodinaStudija=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA STUDENATA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, godina);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Student s;
		s.ID = sqlite3_column_int(stmt.get(), 0);
		s.ImePrezime = (const char*)sqlite3_column_text(stmt.get(), 1);
		s.DatumRodjenja = (const char*)sqlite3_column_text(stmt.get(), 2);
		s.BrojIndexa = (const char*)sqlite3_column_text(stmt.get(), 3);
		s.Godina = sqlite3_column_int(stmt.get(), 4);
		rezultat.push_back(s);
	}
	return rezultat;
}
vector<Predmet>Baza::UzmiSvePredmeteSaOdredjeneGodine(int godina) {
	vector<Predmet>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT * FROM Predmeti WHERE GodinaKojojPredmetPripada=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout <<  "GRESKA PRI PRIPREMI UZIMANJA PREDMETA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, godina);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Predmet p;
		p.ID = sqlite3_column_int(stmt.get(), 0);
		p.Naziv = (const char*)sqlite3_column_text(stmt.get(), 1);
		p.Profesor = (const char*)sqlite3_column_text(stmt.get(), 2);
		p.ECTS = sqlite3_column_int(stmt.get(), 3);
		p.Godina = sqlite3_column_int(stmt.get(), 4);
		rezultat.push_back(p);
	}
	return rezultat;
}
vector<Prijava>Baza::UzmiSvePrijaveZaOdredjenuGodinu(int godina) {
	vector<Prijava>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Prijave.ID, Studenti.PrezimeIme, Studenti.[Index], Studenti.GodinaStudija, Predmeti.Naziv, Predmeti.PredmetniProfesor, Predmeti.ECTSBodovi, Prijave.DatumPrijave, Prijave.DatumPolaganja "
		"FROM Prijave "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Studenti.GodinaStudija=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA PRIJAVA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, godina);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Prijava p;
		p.ID = sqlite3_column_int(stmt.get(), 0);
		p.ImePrezimeStudenta = (const char*)sqlite3_column_text(stmt.get(), 1);
		p.BrojIndexa = (const char*)sqlite3_column_text(stmt.get(), 2);
		p.Godina = sqlite3_column_int(stmt.get(), 3);
		p.NazivPredmeta = (const char*)sqlite3_column_text(stmt.get(), 4);
		p.ImePrezimeProfesora = (const char*)sqlite3_column_text(stmt.get(), 5);
		p.ECTS = sqlite3_column_int(stmt.get(), 6);
		p.DatumPrijave = (const char*)sqlite3_column_text(stmt.get(), 7);
		p.DatumPolaganja = (const char*)sqlite3_column_text(stmt.get(), 8);
		rezultat.push_back(p);
	}
	return rezultat;
}
vector<Prijava>Baza::UzmiMojePrijave(int StudentID) {
	vector<Prijava>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Prijave.ID, Studenti.PrezimeIme, Studenti.[Index], Studenti.GodinaStudija, Predmeti.Naziv, Predmeti.PredmetniProfesor, Predmeti.ECTSBodovi, Prijave.DatumPrijave, Prijave.DatumPolaganja "
		"FROM Prijave "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Prijave.StudentID=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA PRIJAVA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Prijava p;
		p.ID = sqlite3_column_int(stmt.get(), 0);
		p.ImePrezimeStudenta = (const char*)sqlite3_column_text(stmt.get(), 1);
		p.BrojIndexa = (const char*)sqlite3_column_text(stmt.get(), 2);
		p.Godina = sqlite3_column_int(stmt.get(), 3);
		p.NazivPredmeta = (const char*)sqlite3_column_text(stmt.get(), 4);
		p.ImePrezimeProfesora = (const char*)sqlite3_column_text(stmt.get(), 5);
		p.ECTS = sqlite3_column_int(stmt.get(), 6);
		p.DatumPrijave = (const char*)sqlite3_column_text(stmt.get(), 7);
		p.DatumPolaganja = (const char*)sqlite3_column_text(stmt.get(), 8);
		rezultat.push_back(p);
	}
	return rezultat;
}
vector<Ispit>Baza::UzmiSveIspite() {
	vector<Ispit>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Ispiti.ID, Studenti.PrezimeIme, Studenti.[Index], Predmeti.Naziv, Prijave.DatumPolaganja, Ispiti.Ocjena "
		"FROM Ispiti "
		"JOIN Prijave ON Ispiti.PrijavaID=Prijave.ID "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA ISPITA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Ispit i;
		i.ID = sqlite3_column_int(stmt.get(), 0);
		i.ImePrezime = (const char*)sqlite3_column_text(stmt.get(), 1);
		i.BrIndexa = (const char*)sqlite3_column_text(stmt.get(), 2);
		i.Predmet = (const char*)sqlite3_column_text(stmt.get(), 3);
		i.DatumPolaganja = (const char*)sqlite3_column_text(stmt.get(), 4);
		i.Ocjena = sqlite3_column_int(stmt.get(), 5);
		rezultat.push_back(i);
	}
	return rezultat;
}
vector<Ispit>Baza::UzmiMojeIspite(int StudentID) {
	vector<Ispit>rezultat;
	sqlite3_stmt* rawStmt;
	string sql =
		"SELECT Ispiti.ID, Studenti.PrezimeIme, Studenti.[Index], Predmeti.Naziv, Prijave.DatumPolaganja, Ispiti.Ocjena "
		"FROM Ispiti "
		"JOIN Prijave ON Ispiti.PrijavaID=Prijave.ID "
		"JOIN Studenti ON Prijave.StudentID=Studenti.ID "
		"JOIN Predmeti ON Prijave.PredmetID=Predmeti.ID "
		"WHERE Prijave.StudentID=?;";
	int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr);
	if (rc != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA ISPITA:" << sqlite3_errmsg(db) << endl;
		return rezultat;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	while (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Ispit i;
		i.ID = sqlite3_column_int(stmt.get(), 0);
		i.ImePrezime = (const char*)sqlite3_column_text(stmt.get(), 1);
		i.BrIndexa = (const char*)sqlite3_column_text(stmt.get(), 2);
		i.Predmet = (const char*)sqlite3_column_text(stmt.get(), 3);
		i.DatumPolaganja = (const char*)sqlite3_column_text(stmt.get(), 4);
		i.Ocjena = sqlite3_column_int(stmt.get(), 5);
		rezultat.push_back(i);
	}
	return rezultat;
}
int Baza::UnesiRezultateIspita1(vector<pair<int, int>>Rezultati) {
	if (!IzvrsiUpit("BEGIN TRANSACTION;", "GRESKA PRI POKRETANJU TRANSAKCIJE")) {
		return -1;
	}
	for (const auto& x : Rezultati) {
		int PrijavaID = x.first;
		int Ocjena = x.second;
		int rezultat=UnesiOcjenu(PrijavaID, Ocjena);
		if (rezultat != 1) {
			IzvrsiUpit("ROLLBACK;", "GRESKA PRI ROLLBACK-u");
			return rezultat;
		}
	}
	if (!IzvrsiUpit("COMMIT;", "GRESKA PRI COMMIT-u")) {
		IzvrsiUpit("ROLLBACK;", "GRESKA PRI ROLLBACK-u");
		return -1;
	}
	cout << "USPIJESNO UNESENI REZULTATI ISPITA" << endl;
	return 1;
}
void Baza::DodajKorisnika(string UserName, string PassWordHash) {
	sqlite3_stmt* rawStmt;
	string sql =
		"INSERT INTO Korisnici(UserName, PassWordHash) VALUES(?, ?);";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		throw std::runtime_error(sqlite3_errmsg(db));
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, UserName.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, PassWordHash.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
		throw std::runtime_error(sqlite3_errmsg(db));
	}
	cout << "KORISNIK USPIJESNO DODAN" << endl;
}
string Baza::UzmiHash(string UserName) {
	sqlite3_stmt* rawStmt;
	string PassWord = "";
	string sql =
		"SELECT PassWordHash FROM Korisnici WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA PASSWORD-a:" << sqlite3_errmsg(db) << endl;
		return PassWord;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, UserName.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		PassWord = (const char*)sqlite3_column_text(stmt.get(), 0);
	}
	return PassWord;
}
bool Baza::PostaviUlogu(string UserName, string Uloga) {
	sqlite3_stmt* rawStmt;
	string sql =
		"UPDATE Korisnici SET Uloga=? WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI POSTAVLJANJA ULOGE:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Uloga.c_str(), -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt.get(), 2, UserName.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
		cout << "GRESKA PRI POSTAVLJANJU ULOGE:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	cout << "ULOGA USPIJESNO POSTAVLJENJA" << endl;
	return true;
}
string Baza::UzmiUlogu(string UserName) {
	sqlite3_stmt* rawStmt;
	string Uloga = "";
	string sql =
		"SELECT Uloga FROM Korisnici WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA ULOGE:" << sqlite3_errmsg(db) << endl;
		return Uloga;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, UserName.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Uloga = (const char*)sqlite3_column_text(stmt.get(), 0);
	}
	return Uloga;
}
int Baza::BrojAdmina(string admin) {
	sqlite3_stmt* rawStmt;
	int Broj = 0;
	string sql =
		"SELECT COUNT (*) FROM Korisnici WHERE Uloga=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA BROJA ADMIN-a:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, admin.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Broj = sqlite3_column_int(stmt.get(), 0);
	}
	return Broj;
}
bool Baza::PoveziStudentaSaRacunom(string username, string brIndexa) {
	sqlite3_stmt* rawStmt;
	int StudentID = 0;
	string sql =
		"SELECT ID FROM Studenti WHERE [Index]=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZMIANJA ID-a STUDENTA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, brIndexa.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		StudentID = sqlite3_column_int(stmt.get(), 0);
	}
	if (StudentID == 0) {
		cout << "GRESKA PRI POVEZIVANJU STUDENTA SA RACUNOM,TRAZENI STUDENT NE POSTOJI:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	sqlite3_stmt* rawStmt1;
	string sql1 =
		"UPDATE Korisnici SET StudentID=? WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql1.c_str(), -1, &rawStmt1, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI AZURIRANJU KORISNIKA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt1(rawStmt1);
	sqlite3_bind_int(stmt1.get(), 1, StudentID);
	sqlite3_bind_text(stmt1.get(), 2, username.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt1.get()) != SQLITE_DONE) {
		cout << "GRESKA PRI AZURIRANJU KORISNIKA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	cout << "KORISNIK USPIJESNO AZURIRAN" << endl;
	return true;
}
int Baza::UzmiStudentID(string username) {
	sqlite3_stmt* rawStmt;
	int StudentID = -1;
	string sql =
		"SELECT StudentID FROM Korisnici WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA STUDENTID-a:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, username.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		if (sqlite3_column_type(stmt.get(), 0) != SQLITE_NULL) {
			StudentID = sqlite3_column_int(stmt.get(), 0);
		}
	}
	return StudentID;
}
int Baza::StudentPostoji(string brIndexa) {
	sqlite3_stmt* rawStmt;
	int ID = -1;
	string sql =
		"SELECT ID FROM Studenti WHERE [Index]=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA ID-a STUDENTA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, brIndexa.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		ID = sqlite3_column_int(stmt.get(), 0);
	}
	return ID;
}
bool Baza::StudentImaRacun(int StudentID) {
	sqlite3_stmt* rawStmt;
	int count = 0;
	string sql =
		"SELECT COUNT (*) FROM Korisnici WHERE StudentID=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI BROJANJA KORISNIKA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		count = sqlite3_column_int(stmt.get(), 0);
	}
	if (count > 0) {
		return true;
	}
	return false;
}
string Baza::UzmiIndexStudenta(int StudentID) {
	sqlite3_stmt* rawStmt;
	string Index = "";
	string sql =
		"SELECT [Index] FROM Studenti WHERE ID=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI UZIMANJU INDEX-a STUDENTA:" << sqlite3_errmsg(db) << endl;
		return Index;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_int(stmt.get(), 1, StudentID);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Index = (const char*)sqlite3_column_text(stmt.get(), 0);
	}
	return Index;
}
bool Baza::RastaviVezuStudenta(string UserName) {
	sqlite3_stmt* rawStmt;
	string sql =
		"UPDATE Korisnici SET StudentID=NULL WHERE UserName=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI RASTAVLJANJA STUDENTA I RACUNA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, UserName.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) != SQLITE_DONE) {
		cout << "GRESKA PRI RASTAVLJANJU STUDENTA I RACUNA:" << sqlite3_errmsg(db) << endl;
		return false;
	}
	if (sqlite3_changes(db) == 0) {
		return false;
	}
	return true;
}
int Baza::UzmiGodinuPredmeta(string Naziv) {
	sqlite3_stmt* rawStmt;
	int Godina = -1;
	string sql =
		"SELECT GodinaKojojPredmetPripada FROM Predmeti WHERE Naziv=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA GODINE KOJOJ PREDMET PRIPRADA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Naziv.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Godina = sqlite3_column_int(stmt.get(), 0);
	}
	return Godina;
}
int Baza::UzmiGodinuStudenta(string Index) {
	sqlite3_stmt* rawStmt;
	int Godina = -1;
	string sql =
		"SELECT GodinaStudija FROM Studenti WHERE [Index]=?;";
	if (sqlite3_prepare_v2(db, sql.c_str(), -1, &rawStmt, nullptr) != SQLITE_OK) {
		cout << "GRESKA PRI PRIPREMI UZIMANJA GODINE STUDIJA:" << sqlite3_errmsg(db) << endl;
		return -1;
	}
	StmtPtr stmt(rawStmt);
	sqlite3_bind_text(stmt.get(), 1, Index.c_str(), -1, SQLITE_TRANSIENT);
	if (sqlite3_step(stmt.get()) == SQLITE_ROW) {
		Godina = sqlite3_column_int(stmt.get(), 0);
	}
	return Godina;
}