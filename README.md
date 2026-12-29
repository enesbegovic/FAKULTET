# FAKULTET

![Build and Test](https://github.com/enesbegovic/FAKULTET/actions/workflows/build.yml/badge.svg)

REST API u C++ za upravljanje studentima, predmetima, prijavama ispita i ocjenama, sa SQLite bazom. Administrator upravlja podacima, a student prijavljuje ispite i pregleda svoje prijave i rezultate. Projekat sadrži i jednostavniju konzolnu aplikaciju koja koristi istu klasu za rad s bazom.

## Tehnologije

- C++ (Visual Studio 2026)
- SQLite3
- cpp-httplib (HTTP server)
- nlohmann-json
- libsodium (Argon2id)
- OpenSSL (HTTPS)
- vcpkg, Docker
- Google Test i GitHub Actions

## Sigurnost

- **HTTPS:** server koristi `httplib::SSLServer`.
- **Lozinke** se ne čuvaju kao tekst, nego kao Argon2id hash.
- **Autentifikacija** ide preko tokena (`Authorization: Bearer <token>`) koji ima rok trajanja.
- **Deny by default:** bez važećeg tokena dostupne su samo `/`, `/register` i `/login`. Korisnik koji nije admin može koristiti samo izričito dozvoljene rute.
- **Identitet** se uzima iz tokena, a ne iz podataka koje šalje klijent.
- **SQL injection:** korisnički podaci se vežu preko prepared statements.
- **Integritet:** `FOREIGN KEY`, `UNIQUE` i `CHECK` ograničenja u bazi.
- **Transakcije:** ocjene se upisuju sve ili nijedna (`ROLLBACK` pri grešci).

## API rute

| Metoda | Ruta | Pristup | Opis |
|---|---|---|---|
| | `/register` | svi | registracija |
| | `/login` | svi | prijava, vraća token |
| | `/logout` | prijavljeni | odjava |
| GET | `/PredmetiPrveGodine` (i `Druge`, `Trece`) | prijavljeni | predmeti po godini |
| POST | `/PrijaveZaPrvuGodinu` (i `Drugu`, `Trecu`) | prijavljeni | prijava ispita |
| GET | `/moje-prijave` | prijavljeni | vlastite prijave |
| GET | `/moji-ispiti` | prijavljeni | vlastiti rezultati |
| POST | `/Ispiti` | admin | unos ocjena |
| DELETE | `/Ispiti/:predmet/:datumpolaganja` | admin | brisanje rezultata |
| PUT | `/korisnici/:username/uloga` | admin | promjena uloge |
| PUT | `/korisnici/:username/student` | admin | povezivanje računa sa studentom (`brojIndexa`) |
| DELETE | `/korisnici/:username/student` | admin | rastavljanje veze i odjava tog korisnika |
| GET, POST | `/StudentiPrveGodine` (i `Druge`, `Trece`) | admin | pregled i dodavanje studenata |
| DELETE | `/StudentiPrveGodine/:index` (i `Druge`, `Trece`) | admin | brisanje studenta |
| POST | `/PredmetiPrveGodine` (i `Druge`, `Trece`) | admin | dodavanje predmeta |
| DELETE | `/PredmetiPrveGodine/:naziv` (i `Druge`, `Trece`) | admin | brisanje predmeta |
| GET | `/PrijaveZaPrvuGodinu` (i `Drugu`, `Trecu`) | admin | pregled prijava |
| DELETE | `/PrijaveZaPrvuGodinu/:index/:predmet` (i `Drugu`, `Trecu`) | admin | brisanje prijave |
| GET | `/Ispiti` | admin | pregled svih rezultata |
| GET | `/` | svi | provjera da server radi |


Primjer tijela za `POST /Ispiti`:

```json
{ "rezultati": [ { "prijava": 1, "ocjena": 8 } ] }
```

Statusi: `201` uneseno, `400` neispravan zahtjev, `404` nema prijave, `409` ocjena već postoji, `500` greška baze.

## Struktura baze

| Tabela | Kolone i ograničenja |
|---|---|
| Studenti | ID, PrezimeIme, DatumRodjenja, Index (UNIQUE), GodinaStudija (1-5) |
| Predmeti | ID, Naziv (UNIQUE), PredmetniProfesor, ECTSBodovi, GodinaKojojPredmetPripada (1-5) |
| Prijave | ID, StudentID (FK), PredmetID (FK), DatumPrijave, DatumPolaganja |
| Ispiti | ID, PrijavaID (FK, UNIQUE), Ocjena (5-10) |
| Korisnici | ID, UserName (UNIQUE), PassWordHash, Uloga |

Strani ključevi u `Prijave` i `Ispiti` koriste `ON DELETE RESTRICT`. Ocjena 5 znači da student nije položio.

## Pokretanje

1. Instalirati Visual Studio 2026 (C++) i vcpkg.
2. Otvoriti `FAKULTET.slnx` i uraditi Build (x64).
3. Napraviti certifikat za HTTPS (vidi ispod).
4. Pokrenuti projekat `FAKULTET_Server` (API na `https://localhost:8080`) ili `FAKULTET` (konzola).

### Certifikat

`cert.pem` i `key.pem` nisu u repozitoriju. Za lokalni razvoj napraviti samopotpisani certifikat u folderu `FAKULTET` (npr. iz Git Bash-a), a za `Common Name` upisati `localhost`:

```bash
openssl req -x509 -newkey rsa:2048 -nodes -keyout key.pem -out cert.pem -days 365
```

### Prvi admin

Nema automatskog kreiranja admina. Registrujte korisnika preko `/register`, pa mu ručno postavite ulogu u bazi:

```sql
UPDATE Korisnici SET Uloga = 'admin' WHERE UserName = 'vase_korisnicko_ime';
```

## Docker

Potrebni su `cert.pem` i `key.pem` u folderu `FAKULTET`. Komande su za PowerShell, iz roota repozitorija:

```powershell
docker build -t fakultet .
docker run --rm --init -p 8080:8080 -v "${PWD}/FAKULTET/cert.pem:/app/cert.pem" -v "${PWD}/FAKULTET/key.pem:/app/key.pem" fakultet
```

Baza u kontejneru počinje prazna i briše se kad se kontejner ugasi.

## Testovi

Google Test testovi su u projektu `FAKULTET_Testovi` (Test → Run All Tests).

GitHub Actions pokreće build i testove (`.github/workflows/build.yml`).
