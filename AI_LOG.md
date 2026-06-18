# Raport z pracy z AI - Crypto Exchange Simulator

## Sklad grupy i podzial rol
|-----------------|------|----------------|
| Elina Zarytska | Prompt Engineer / Architekt | Analiza wymagan, podzial projektu na funkcje, decyzja o strukturach danych, przygotowanie dokumentacji |
| Pawel Kaminski | Code Reviewer / Analityk kodu oraz Tester / Dokumentalista | Weryfikacja wskaznikow, alokacji i zwalniania pamieci, kompilacja, testy menu, opis procesu |

Poniewaz grupa ma 2 osoby, role Code Reviewera i Testera zostaly polaczone.

## Uzyte narzedzia AI

- Codex / ChatGPT jako asystent programistyczny do analizy PDF, implementacji i weryfikacji projektu.

## Najwazniejsze prompty

### Prompt 1: Analiza wymagan

**Zapytanie:** Przygotuj projekt C na podstawie karty pracy "Symulator Gieldy Kryptowalut". Zastap tablice statyczna dynamiczna lista jednokierunkowa i dodaj wymagane funkcje.

**Odpowiedz AI:** AI wskazalo potrzebne struktury: `Order`, `OrderNode`, `Trade`, `Exchange`, `Portfolio`; zaproponowalo funkcje `add_order_dynamic`, `remove_order`, `free_order_list`, `match_orders` i zapis CSV.

**Ocena:** Plan byl poprawny. Wprowadzono dodatkowe ograniczenia walidacji danych wejsciowych, aby uniknac pustych symboli, cen ujemnych i zerowych ilosci.

### Prompt 2: Implementacja listy i matching engine

**Zapytanie:** Zaimplementuj dynamiczna ksiege zlecen i automatyczne dopasowywanie zlecen BUY/SELL tego samego symbolu.

**Odpowiedz AI:** AI wygenerowalo kod oparty o `malloc`, wskazniki do wskaznikow przy usuwaniu wezlow i petle wyszukujaca najlepsza oferte sprzedazy.

**Ocena:** Kod wymagal przegladu pod katem usuwania wezlow w trakcie iteracji. Poprawiono algorytm tak, aby po transakcji usuwac wypelnione wezly przez osobna funkcje `remove_filled_orders`.

### Prompt 3: Dokumentacja i kompilacja

**Zapytanie:** Przygotuj Makefile, README oraz przykladowy AI_LOG.md zgodny z wymaganiami zadania.

**Odpowiedz AI:** AI utworzylo pliki pomocnicze, opis kompilacji i sekcje raportu.

**Ocena:** Dokumentacja zostala uzupelniona o dwie sytuacje z bledami AI oraz sposob ich naprawy, poniewaz karta pracy wymaga takiej sekcji.

## Bledy AI - co poszlo nie tak

### Blad 1: Utrata wskaznika po realloc

**Co wygenerowalo AI:** Pierwsza propozycja powiekszania portfela przypisywala wynik `realloc` bezposrednio do `portfolio->positions`.

**Na czym polegal blad:** Jesli `realloc` zwroci `NULL`, oryginalny wskaznik zostaje utracony i powstaje wyciek pamieci.

**Jak naprawilismy:** Zastosowano wskaznik tymczasowy `new_positions`. Dopiero po sprawdzeniu, ze nie jest `NULL`, wartosc trafia do `portfolio->positions`.

### Blad 2: Usuwanie wezla listy podczas iteracji

**Co wygenerowalo AI:** W jednej wersji matching engine usuwal zrealizowane zlecenie bezposrednio w petli po liscie.

**Na czym polegal blad:** Iterator mogl wskazywac na zwolniony wezel, co prowadzi do niezdefiniowanego zachowania.

**Jak naprawilismy:** Po kazdej transakcji oznaczamy zlecenia jako nieaktywne, zmniejszamy ilosc, a nastepnie wywolujemy `remove_filled_orders`, ktora bezpiecznie usuwa wezly przez `OrderNode **current`.

## Wnioski

- Dynamiczna lista usuwa limit 5 zlecen z wersji alfa.
- Najwazniejsze w C jest pilnowanie wlasnosci pamieci: kazde `malloc` i `realloc` musi miec jasne miejsce zwolnienia.
- AI bylo pomocne przy szybkim szkicu architektury, ale kod wskaznikowy wymagal recznego review.
- Najtrudniejsze elementy to bezpieczne usuwanie elementow listy i obsluga bledow alokacji.
