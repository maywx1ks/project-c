# Dane testowe do sprawdzenia programu

Ten plik zawiera przykladowe dane, ktore pozwalaja sprawdzic kazda funkcje programu z menu.

## Uruchomienie testu

1. Skompiluj program:

```bat
build.bat
```

2. Uruchom program:

```bat
.\crypto_exchange.exe
```

Po starcie program sam dodaje dane demonstracyjne:

| ID | Symbol | Typ | Cena | Ilosc |
|----|--------|-----|------|-------|
| 1 | BTC | KUP | 67500.00 | 0.50 |
| 2 | BTC | SPRZEDAJ | 68000.00 | 0.30 |
| 3 | ETH | KUP | 3200.00 | 2.00 |
| 4 | ETH | SPRZEDAJ | 3250.00 | 1.50 |
| 5 | BTC | KUP | 67800.00 | 0.20 |
| 6 | SOL | KUP | 145.00 | 10.00 |
| 7 | SOL | SPRZEDAJ | 144.50 | 5.00 |
| 8 | BTC | SPRZEDAJ | 67400.00 | 0.25 |

Program od razu wykonuje pasujace transakcje dla BTC i SOL, dlatego w menu zobaczysz juz czesciowo zmieniona ksiege zlecen oraz historie transakcji.

Uwaga: po kazdej wykonanej akcji program pokazuje komunikat:

```text
Nacisnij Enter, aby wrocic do menu...
```

Nacisnij wtedy Enter. Dzieki temu ekran jest czyszczony i stare menu nie zostaje na konsoli.

## Test 1 - wyswietlenie ksiegi zlecen

W menu wpisz:

```text
2
```

Oczekiwany efekt:

- program wyswietla aktywne zlecenia,
- widac kolumny `ID`, `SYMBOL`, `TYP`, `CENA($)`, `ILOSC`, `STATUS`,
- liczba zlecen nie jest ograniczona do 5.

## Test 2 - dodanie zlecenia, ktore nie pasuje do zadnej transakcji

W menu wpisz:

```text
1
ADA
1
0.45
100
```

Znaczenie danych:

- `1` - dodanie zlecenia,
- `ADA` - symbol,
- `1` - typ KUP,
- `0.45` - cena,
- `100` - ilosc.

Potem wpisz:

```text
2
```

Oczekiwany efekt:

- w ksiedze zlecen pojawia sie nowe zlecenie `ADA KUP`,
- program nadaje mu nowe ID,
- lista nadal dziala dynamicznie.

## Test 3 - dodanie pasujacej pary BUY/SELL

Najpierw dodaj zlecenie kupna:

```text
1
DOT
1
7.50
20
```

Nastepnie dodaj zlecenie sprzedazy:

```text
1
DOT
2
7.20
8
```

Teraz uruchom dopasowanie:

```text
3
```

Oczekiwany efekt:

- program wypisuje komunikat `[TRANSAKCJA] DOT`,
- wykonana ilosc to `8`, bo zlecenie sprzedazy mialo mniejsza ilosc,
- zlecenie sprzedazy zostaje usuniete jako wykonane,
- zlecenie kupna DOT zostaje w ksiedze z pozostala iloscia `12`.

## Test 4 - historia transakcji

W menu wpisz:

```text
4
```

Oczekiwany efekt:

- widac transakcje startowe BTC i SOL,
- po wykonaniu Testu 3 widac takze transakcje DOT,
- tabela zawiera ID transakcji, czas, symbol, ID zlecen BUY i SELL, cene oraz ilosc.

## Test 5 - zapis historii do CSV

W menu wpisz:

```text
5
```

Oczekiwany efekt:

- program wypisuje komunikat `[ZAPIS] Historia transakcji zapisana do trades.csv`,
- plik `trades.csv` zawiera naglowek i wiersze transakcji,
- po otwarciu pliku widac kolumny:
  `id,timestamp,symbol,buy_order_id,sell_order_id,price,quantity,total`.

## Test 6 - symulacja zmiany ceny

W menu wpisz:

```text
6
BTC
67500
5
```

Znaczenie danych:

- `BTC` - symbol,
- `67500` - cena poczatkowa,
- `5` - liczba tickow.

Oczekiwany efekt:

- program wyswietla 5 kolejnych cen BTC,
- kazda cena jest losowo zmieniona o okolo +/- 2%.

## Test 7 - portfel

W menu wpisz:

```text
7
```

Oczekiwany efekt:

- widac saldo USD,
- widac pozycje krypto kupione w wykonanych transakcjach,
- po Test 3 powinna pojawic sie lub zwiekszyc pozycja DOT.

Uwaga: portfel w tym projekcie jest uproszczony. Aktualizuje kupione kryptowaluty i zmniejsza USD po transakcjach wykonanych przez matching engine.

## Test 8 - usuniecie zlecenia

Najpierw wyswietl ksiege:

```text
2
```

Wybierz ID aktywnego zlecenia, na przyklad ID zlecenia ADA z Testu 2.

Nastepnie wpisz:

```text
8
[ID_ZLECENIA]
```

Przyklad:

```text
8
9
```

Potem ponownie wpisz:

```text
2
```

Oczekiwany efekt:

- usuniete zlecenie nie jest juz widoczne w ksiedze,
- program wypisuje `[OK] Usunieto zlecenie #...`.

## Test 9 - walidacja blednych danych

Sprawdz, czy program odrzuca niepoprawne dane.

### Niepoprawna cena

```text
1
BTC
1
-10
1
```

Oczekiwany efekt:

- program wypisuje blad,
- zlecenie nie zostaje dodane.

### Niepoprawna ilosc

```text
1
ETH
2
3000
0
```

Oczekiwany efekt:

- program wypisuje blad,
- zlecenie nie zostaje dodane.

### Niepoprawny typ zlecenia

```text
1
SOL
9
150
2
```

Oczekiwany efekt:

- program wypisuje `[BLAD] Niepoprawny typ.`

## Test 10 - wyjscie z programu i zwalnianie pamieci

W menu wpisz:

```text
0
```

Oczekiwany efekt:

- program zapisuje historie do `trades.csv`,
- zwalnia liste zlecen,
- zwalnia historie transakcji,
- zwalnia portfel,
- wypisuje komunikat:

```text
Pamiec zwolniona poprawnie. Brak znanych wyciekow.
```

## Pelny przykladowy scenariusz do wpisania

Ponizsza sekwencja sprawdza najwazniejsze funkcje. Puste linie oznaczaja dodatkowe nacisniecie Enter po komunikacie programu:

```text

2

1
ADA
1
0.45
100

1
DOT
1
7.50
20

1
DOT
2
7.20
8

3

4

5

6
BTC
67500
5

7

2

0
```

Po tym tescie sprawdz plik `trades.csv`.
