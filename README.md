# Crypto Exchange Simulator

Projekt zaliczeniowy w jezyku C przygotowany na podstawie karty pracy **Projekt A: Symulator Gieldy Kryptowalut**.

Program symuluje prosta gielde kryptowalut. Uzytkownik moze dodawac zlecenia kupna i sprzedazy, ogladac ksiege zlecen, dopasowywac transakcje, zapisywac historie do pliku CSV, symulowac zmiany cen oraz sprawdzac prosty portfel.

## Sklad grupy

| Imie i nazwisko | Rola |
|-----------------|------|
| Elina Zarytska | Prompt Engineer / Architekt |
| Pawel Kaminski | Code Reviewer / Analityk kodu oraz Tester / Dokumentalista |

## Najwazniejsze wymagania z zadania

Wersja startowa programu miala statyczna tablice `orderBook[MAX_ORDERS]`, ktora pozwalala zapisac tylko 5 zlecen. W projekcie zostalo to zastapione dynamiczna lista jednokierunkowa:

- kazde zlecenie jest przechowywane w osobnym wezle `OrderNode`,
- nowy wezel jest tworzony przez `malloc`,
- usuwanie zlecen i koniec programu zwalniaja pamiec przez `free`,
- liczba zlecen nie jest ograniczona stala `MAX_ORDERS`,
- program ma funkcje `add_order_dynamic`, `remove_order`, `free_order_list`.

## Pliki w projekcie

### `main.c`

Glowny plik z kodem programu. Zawiera:

- definicje struktur danych,
- funkcje obslugi listy zlecen,
- mechanizm dopasowywania zlecen,
- zapis historii transakcji do `trades.csv`,
- menu tekstowe,
- funkcje zwalniania pamieci.

### `README.md`

Ten plik. Zawiera opis projektu, instrukcje kompilacji, opis plikow oraz wyjasnienie dzialania programu.

### `AI_LOG.md`

Raport wymagany w karcie pracy. Zawiera:

- sklad grupy i role,
- uzyte narzedzia AI,
- przykladowe prompty,
- opis bledow AI,
- wnioski z pracy.

### `TEST_DATA.md`

Przykladowe dane do recznego sprawdzenia kazdej funkcji programu. Plik opisuje, co wpisac w menu i jaki efekt powinien sie pojawic.

### `Makefile`

Plik do kompilacji na systemach, gdzie dziala `make`.

### `build.bat`

Prosty skrypt kompilacji dla Windows. Jest najwygodniejszy w tym projekcie, poniewaz na niektorych komputerach `mingw32-make` moze miec problem ze sciezkami zawierajacymi znaki narodowe.

### `trades.csv`

Plik z historia transakcji. Program tworzy lub nadpisuje go automatycznie. Kolumny:

- `id` - numer transakcji,
- `timestamp` - czas transakcji,
- `symbol` - symbol kryptowaluty,
- `buy_order_id` - ID zlecenia kupna,
- `sell_order_id` - ID zlecenia sprzedazy,
- `price` - cena wykonania,
- `quantity` - ilosc kryptowaluty,
- `total` - wartosc transakcji.

### `Karta_Pracy_A_Gielda_Kryptowalut.pdf`

Oryginalna karta pracy z trescia zadania.

### `tools/extract-pdf-text.js`

Pomocniczy skrypt uzyty do odczytania tekstu z pliku PDF. Nie jest potrzebny do uruchomienia programu.

## Struktury danych w `main.c`

### `OrderType`

Typ wyliczeniowy okreslajacy rodzaj zlecenia:

- `BUY` - kupno,
- `SELL` - sprzedaz.

### `Order`

Przechowuje pojedyncze zlecenie:

- `id` - unikalny numer zlecenia,
- `symbol` - symbol kryptowaluty, np. BTC, ETH, SOL,
- `type` - typ zlecenia,
- `price` - cena w USD,
- `quantity` - ilosc kryptowaluty,
- `active` - informacja, czy zlecenie jest nadal aktywne.

### `OrderNode`

Wezel listy jednokierunkowej. Zawiera:

- pole `order`,
- wskaznik `next` na nastepny wezel.

To jest najwazniejsza zmiana wzgledem kodu startowego. Zamiast statycznej tablicy program buduje liste w pamieci dynamicznej.

### `Trade`

Element historii transakcji. Zawiera informacje o wykonanej transakcji i wskaznik na nastepny wpis historii.

### `Exchange`

Glowny stan gieldy. Zawiera:

- wskaznik na liste zlecen,
- wskaznik na liste transakcji,
- licznik aktywnych zlecen,
- nastepne ID zlecenia,
- nastepne ID transakcji.

### `Portfolio`

Prosty portfel uzytkownika. Zawiera:

- saldo USD,
- dynamiczna tablice pozycji krypto,
- liczbe pozycji,
- aktualna pojemnosc tablicy.

Tablica pozycji jest powiekszana przez `realloc`.

## Najwazniejsze funkcje

### `add_order_dynamic`

Tworzy nowe zlecenie:

1. Sprawdza, czy symbol, cena i ilosc sa poprawne.
2. Alokuje pamiec przez `malloc`.
3. Wypelnia strukture `Order`.
4. Wstawia wezel do posortowanej listy.
5. Zwraca ID nowego zlecenia.

### `remove_order`

Usuwa zlecenie o podanym ID:

1. Przechodzi po liscie zlecen.
2. Szuka wezla z odpowiednim `id`.
3. Przepina wskazniki listy.
4. Zwalnia pamiec usuwanego wezla przez `free`.

### `display_order_book`

Wyswietla aktualna ksiege zlecen. Dziala na dynamicznej liscie, a nie na tablicy.

### `match_orders`

Dopasowuje zlecenia kupna i sprzedazy:

1. Szuka aktywnego zlecenia `BUY`.
2. Dla tego samego symbolu szuka zlecenia `SELL`, gdzie cena sprzedazy jest mniejsza lub rowna cenie kupna.
3. Wykonuje transakcje na najmniejszej mozliwej ilosci z obu zlecen.
4. Zmniejsza pozostale ilosci.
5. Zapisuje transakcje w historii i w pliku CSV.
6. Usuwa zrealizowane zlecenia z listy.

### `register_trade`

Tworzy wpis historii transakcji, dopisuje go do listy transakcji, zapisuje do `trades.csv` i aktualizuje portfel.

### `save_all_trades_to_csv`

Zapisuje cala historie transakcji do pliku `trades.csv`.

### `free_order_list`, `free_trade_list`, `free_portfolio`

Zwalniaja pamiec zaalokowana dynamicznie. To wazne, poniewaz wymaganie zadania mowi, ze kazde `malloc` lub `realloc` musi miec odpowiadajace zwolnienie pamieci.

## Kompilacja

Najprostszy sposob na Windows:

```bat
build.bat
```

Alternatywnie bezposrednio przez GCC:

```bat
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o crypto_exchange.exe
```

Na Linux/macOS:

```sh
make
```

albo:

```sh
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 main.c -o crypto_exchange
```

## Uruchomienie

Windows:

```bat
.\crypto_exchange.exe
```

Linux/macOS:

```sh
./crypto_exchange
```

Po uruchomieniu program automatycznie dodaje dane demonstracyjne, wyswietla ksiege zlecen, wykonuje pierwsze dopasowania i przechodzi do menu.

## Menu programu

```text
1. Dodaj zlecenie
2. Pokaz ksiege zlecen
3. Dopasuj zlecenia
4. Pokaz historie transakcji
5. Zapisz historie do trades.csv
6. Symuluj zmiane ceny
7. Pokaz portfel
8. Usun zlecenie
0. Wyjscie
```

## Przykladowy przebieg

1. Uruchom program.
2. Wybierz `2`, aby zobaczyc ksiege zlecen.
3. Wybierz `1`, aby dodac nowe zlecenie.
4. Wybierz `3`, aby dopasowac zlecenia.
5. Wybierz `4`, aby zobaczyc historie.
6. Wybierz `5`, aby zapisac historie do CSV.
7. Wybierz `7`, aby zobaczyc portfel.
8. Wybierz `0`, aby zakonczyc program.

Dokladne dane testowe sa w pliku `TEST_DATA.md`.

## Zarzadzanie pamiecia

Program uzywa pamieci dynamicznej w trzech miejscach:

- `malloc` dla nowych zlecen `OrderNode`,
- `malloc` dla historii transakcji `Trade`,
- `realloc` dla dynamicznej tablicy pozycji w portfelu.

Pamiec jest zwalniana przy:

- usuwaniu pojedynczego zlecenia,
- usuwaniu zlecen zrealizowanych,
- zakonczeniu programu.

Dzieki temu program spelnia wymaganie dotyczace dynamicznego zarzadzania pamiecia.
