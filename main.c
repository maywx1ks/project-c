#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_SYMBOL 10
#define INPUT_SIZE 128
#define TRADES_FILE "trades.csv"

typedef enum {
    BUY = 0,
    SELL = 1
} OrderType;

/* Pojedyncze zlecenie gieldowe: symbol, typ, cena, ilosc i status aktywnosci. */
typedef struct {
    int id;
    char symbol[MAX_SYMBOL];
    OrderType type;
    double price;
    double quantity;
    int active;
} Order;

/* Wezel listy jednokierunkowej. Zastepuje statyczna tablice z kodu startowego. */
typedef struct OrderNode {
    Order order;
    struct OrderNode *next;
} OrderNode;

/* Wpis historii transakcji. Historia tez jest lista jednokierunkowa. */
typedef struct Trade {
    int id;
    int buy_order_id;
    int sell_order_id;
    char symbol[MAX_SYMBOL];
    double price;
    double quantity;
    char timestamp[32];
    struct Trade *next;
} Trade;

/* Glowny stan gieldy: lista zlecen, lista transakcji i liczniki ID. */
typedef struct {
    OrderNode *orders;
    Trade *trades;
    int order_count;
    int next_order_id;
    int next_trade_id;
} Exchange;

/* Jedna pozycja w portfelu, np. BTC = 0.25. */
typedef struct {
    char symbol[MAX_SYMBOL];
    double quantity;
} Position;

/* Portfel uzywa dynamicznej tablicy pozycji powiekszanej przez realloc. */
typedef struct {
    double usd;
    Position *positions;
    size_t count;
    size_t capacity;
} Portfolio;

static const char *order_type_name(OrderType type) {
    return type == BUY ? "KUP" : "SPRZEDAJ";
}

static void trim_newline(char *text) {
    size_t len = strlen(text);
    if (len > 0 && text[len - 1] == '\n') {
        text[len - 1] = '\0';
    }
}

/* Czyści ekran konsoli, aby poprzednie menu nie zostawalo nad nowym widokiem. */
static void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/* Zatrzymuje widok wyniku akcji, zanim program wyczysci ekran i pokaze menu. */
static void wait_for_enter(const char *message) {
    char buffer[INPUT_SIZE];

    printf("%s", message);
    fgets(buffer, sizeof(buffer), stdin);
}

static void normalize_symbol(char *symbol) {
    for (size_t i = 0; symbol[i] != '\0'; i++) {
        symbol[i] = (char)toupper((unsigned char)symbol[i]);
    }
}

static void copy_symbol(char destination[MAX_SYMBOL], const char *source) {
    size_t i = 0;

    while (i < MAX_SYMBOL - 1 && source[i] != '\0') {
        destination[i] = source[i];
        i++;
    }
    destination[i] = '\0';
}

/* Bezpieczne odczytywanie danych z menu: fgets + usuniecie znaku nowej linii. */
static int read_line(const char *prompt, char *buffer, size_t size) {
    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        return 0;
    }
    trim_newline(buffer);
    return 1;
}

/* Parsuje liczbe calkowita i odrzuca tekst typu "12abc". */
static int read_int(const char *prompt, int *value) {
    char buffer[INPUT_SIZE];
    char *end = NULL;
    long parsed;

    if (!read_line(prompt, buffer, sizeof(buffer))) {
        return 0;
    }

    errno = 0;
    parsed = strtol(buffer, &end, 10);
    if (errno != 0 || end == buffer || *end != '\0') {
        return 0;
    }

    *value = (int)parsed;
    return 1;
}

/* Parsuje liczbe zmiennoprzecinkowa uzywana dla ceny i ilosci. */
static int read_double(const char *prompt, double *value) {
    char buffer[INPUT_SIZE];
    char *end = NULL;
    double parsed;

    if (!read_line(prompt, buffer, sizeof(buffer))) {
        return 0;
    }

    errno = 0;
    parsed = strtod(buffer, &end);
    if (errno != 0 || end == buffer || *end != '\0') {
        return 0;
    }

    *value = parsed;
    return 1;
}

static void init_exchange(Exchange *exchange) {
    exchange->orders = NULL;
    exchange->trades = NULL;
    exchange->order_count = 0;
    exchange->next_order_id = 1;
    exchange->next_trade_id = 1;
}

static void init_portfolio(Portfolio *portfolio) {
    portfolio->usd = 100000.0;
    portfolio->positions = NULL;
    portfolio->count = 0;
    portfolio->capacity = 0;
}

static int ensure_portfolio_capacity(Portfolio *portfolio) {
    Position *new_positions;
    size_t new_capacity;

    if (portfolio->count < portfolio->capacity) {
        return 1;
    }

    new_capacity = portfolio->capacity == 0 ? 4 : portfolio->capacity * 2;
    /* Wynik realloc trafia najpierw do zmiennej tymczasowej, aby nie zgubic starej tablicy przy bledzie. */
    new_positions = realloc(portfolio->positions, new_capacity * sizeof(Position));
    if (new_positions == NULL) {
        printf("[BLAD] Nie udalo sie powiekszyc portfela.\n");
        return 0;
    }

    portfolio->positions = new_positions;
    portfolio->capacity = new_capacity;
    return 1;
}

/* Zwraca istniejaca pozycje w portfelu albo tworzy nowa, gdy symbol pojawia sie pierwszy raz. */
static Position *find_or_create_position(Portfolio *portfolio, const char *symbol) {
    for (size_t i = 0; i < portfolio->count; i++) {
        if (strcmp(portfolio->positions[i].symbol, symbol) == 0) {
            return &portfolio->positions[i];
        }
    }

    if (!ensure_portfolio_capacity(portfolio)) {
        return NULL;
    }

    copy_symbol(portfolio->positions[portfolio->count].symbol, symbol);
    portfolio->positions[portfolio->count].quantity = 0.0;
    portfolio->count++;
    return &portfolio->positions[portfolio->count - 1];
}

/* Po transakcji kupna zwieksza stan kryptowaluty i zmniejsza saldo USD. */
static void apply_trade_to_portfolio(Portfolio *portfolio, const char *symbol, double price, double quantity) {
    Position *position = find_or_create_position(portfolio, symbol);
    if (position == NULL) {
        return;
    }

    position->quantity += quantity;
    portfolio->usd -= price * quantity;
}

static void display_portfolio(const Portfolio *portfolio) {
    printf("\nPORTFEL UZYTKOWNIKA\n");
    printf("USD: %.2f\n", portfolio->usd);
    if (portfolio->count == 0) {
        printf("Brak pozycji krypto.\n\n");
        return;
    }

    printf("%-10s %14s\n", "SYMBOL", "ILOSC");
    printf("--------------------------\n");
    for (size_t i = 0; i < portfolio->count; i++) {
        printf("%-10s %14.6f\n", portfolio->positions[i].symbol, portfolio->positions[i].quantity);
    }
    printf("\n");
}

/* Ustala kolejnosc w ksiedze: symbol, potem BUY przed SELL, potem najlepsza cena. */
static int order_should_come_before(const Order *left, const Order *right) {
    int symbol_cmp = strcmp(left->symbol, right->symbol);

    if (symbol_cmp != 0) {
        return symbol_cmp < 0;
    }

    if (left->type != right->type) {
        return left->type == BUY;
    }

    if (left->type == BUY) {
        return left->price > right->price;
    }

    return left->price < right->price;
}

/* Wstawia nowy wezel od razu w posortowane miejsce listy jednokierunkowej. */
static void insert_order_sorted(Exchange *exchange, OrderNode *node) {
    OrderNode **current = &exchange->orders;

    while (*current != NULL && order_should_come_before(&(*current)->order, &node->order)) {
        current = &(*current)->next;
    }

    node->next = *current;
    *current = node;
    exchange->order_count++;
}

/* Tworzy nowe zlecenie przez malloc i dodaje je do dynamicznej listy. */
static int add_order_dynamic(Exchange *exchange, const char *symbol, OrderType type, double price, double quantity) {
    OrderNode *node;

    if (symbol == NULL || symbol[0] == '\0' || price <= 0.0 || quantity <= 0.0) {
        printf("[BLAD] Niepoprawne dane zlecenia.\n");
        return -1;
    }

    node = malloc(sizeof(OrderNode));
    if (node == NULL) {
        printf("[BLAD] Brak pamieci dla nowego zlecenia.\n");
        return -1;
    }

    node->order.id = exchange->next_order_id++;
    copy_symbol(node->order.symbol, symbol);
    normalize_symbol(node->order.symbol);
    node->order.type = type;
    node->order.price = price;
    node->order.quantity = quantity;
    node->order.active = 1;
    node->next = NULL;

    insert_order_sorted(exchange, node);

    printf("[OK] Zlecenie #%d: %s %s %.4f @ $%.2f\n",
           node->order.id,
           order_type_name(type),
           node->order.symbol,
           quantity,
           price);

    return node->order.id;
}

/* Usuwa zlecenie o podanym ID i zwalnia pamiec wezla. */
static int remove_order(Exchange *exchange, int order_id) {
    OrderNode **current = &exchange->orders;
    OrderNode *to_delete;

    while (*current != NULL) {
        if ((*current)->order.id == order_id) {
            to_delete = *current;
            *current = to_delete->next;
            free(to_delete);
            exchange->order_count--;
            printf("[OK] Usunieto zlecenie #%d.\n", order_id);
            return 1;
        }
        current = &(*current)->next;
    }

    printf("[INFO] Nie znaleziono zlecenia #%d.\n", order_id);
    return 0;
}

/* Czyści z listy zlecenia wykonane w calosci po dopasowaniu transakcji. */
static void remove_filled_orders(Exchange *exchange) {
    OrderNode **current = &exchange->orders;
    OrderNode *to_delete;

    while (*current != NULL) {
        if ((*current)->order.quantity <= 0.0000001 || (*current)->order.active == 0) {
            to_delete = *current;
            *current = to_delete->next;
            free(to_delete);
            exchange->order_count--;
        } else {
            current = &(*current)->next;
        }
    }
}

/* Wyswietla aktualna zawartosc dynamicznej listy zlecen. */
static void display_order_book(const Exchange *exchange) {
    const OrderNode *node = exchange->orders;

    printf("\nKSIEGA ZLECEN GIELDY\n");
    printf("---------------------------------------------------------------\n");
    printf("%-4s %-8s %-9s %12s %12s %-8s\n", "ID", "SYMBOL", "TYP", "CENA($)", "ILOSC", "STATUS");
    printf("---------------------------------------------------------------\n");

    if (node == NULL) {
        printf("Brak aktywnych zlecen.\n");
    }

    while (node != NULL) {
        printf("%-4d %-8s %-9s %12.2f %12.4f %-8s\n",
               node->order.id,
               node->order.symbol,
               order_type_name(node->order.type),
               node->order.price,
               node->order.quantity,
               node->order.active ? "AKTYWNE" : "ZAMKN.");
        node = node->next;
    }

    printf("---------------------------------------------------------------\n");
    printf("Laczna liczba aktywnych zlecen: %d\n\n", exchange->order_count);
}

static void current_timestamp(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *local = localtime(&now);

    if (local == NULL) {
        strncpy(buffer, "unknown", size - 1);
        buffer[size - 1] = '\0';
        return;
    }

    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local);
}

static int trades_file_has_content(void) {
    FILE *file = fopen(TRADES_FILE, "r");
    int has_content;

    if (file == NULL) {
        return 0;
    }

    has_content = fgetc(file) != EOF;
    fclose(file);
    return has_content;
}

/* Probuje dopisac pojedyncza transakcje do CSV; bledy nie przerywaja dzialania gieldy. */
static int append_trade_to_csv(const Trade *trade) {
    int write_header = !trades_file_has_content();
    FILE *file = fopen(TRADES_FILE, "a");

    if (file == NULL) {
        return 0;
    }

    if (write_header) {
        fprintf(file, "id,timestamp,symbol,buy_order_id,sell_order_id,price,quantity,total\n");
    }

    fprintf(file, "%d,%s,%s,%d,%d,%.2f,%.8f,%.2f\n",
            trade->id,
            trade->timestamp,
            trade->symbol,
            trade->buy_order_id,
            trade->sell_order_id,
            trade->price,
            trade->quantity,
            trade->price * trade->quantity);

    fclose(file);
    return 1;
}

/* Rejestruje transakcje w pamieci, zapisuje ja do CSV i aktualizuje portfel. */
static void register_trade(Exchange *exchange,
                           Portfolio *portfolio,
                           Order *buy,
                           Order *sell,
                           double quantity,
                           double price) {
    Trade *trade = malloc(sizeof(Trade));
    Trade **current;

    if (trade == NULL) {
        printf("[BLAD] Brak pamieci dla historii transakcji.\n");
        return;
    }

    trade->id = exchange->next_trade_id++;
    trade->buy_order_id = buy->id;
    trade->sell_order_id = sell->id;
    copy_symbol(trade->symbol, buy->symbol);
    trade->price = price;
    trade->quantity = quantity;
    current_timestamp(trade->timestamp, sizeof(trade->timestamp));
    trade->next = NULL;

    current = &exchange->trades;
    while (*current != NULL) {
        current = &(*current)->next;
    }
    *current = trade;

    append_trade_to_csv(trade);
    apply_trade_to_portfolio(portfolio, trade->symbol, price, quantity);

    printf("[TRANSAKCJA] %s: %.4f @ $%.2f, BUY #%d z SELL #%d\n",
           trade->symbol,
           trade->quantity,
           trade->price,
           trade->buy_order_id,
           trade->sell_order_id);
}

/* Szuka najlepszej oferty sprzedazy pasujacej do danego zlecenia kupna. */
static OrderNode *find_matching_sell(OrderNode *orders, const Order *buy) {
    OrderNode *best = NULL;

    for (OrderNode *node = orders; node != NULL; node = node->next) {
        Order *candidate = &node->order;
        if (candidate->active &&
            candidate->type == SELL &&
            strcmp(candidate->symbol, buy->symbol) == 0 &&
            candidate->price <= buy->price &&
            candidate->quantity > 0.0) {
            if (best == NULL || candidate->price < best->order.price) {
                best = node;
            }
        }
    }

    return best;
}

/* Matching engine: laczy BUY i SELL tego samego symbolu, gdy BUY price >= SELL price. */
static int match_orders(Exchange *exchange, Portfolio *portfolio) {
    int trade_count = 0;
    int matched;

    do {
        matched = 0;
        for (OrderNode *buy_node = exchange->orders; buy_node != NULL; buy_node = buy_node->next) {
            OrderNode *sell_node;
            double quantity;
            double price;

            if (!buy_node->order.active || buy_node->order.type != BUY || buy_node->order.quantity <= 0.0) {
                continue;
            }

            sell_node = find_matching_sell(exchange->orders, &buy_node->order);
            if (sell_node == NULL) {
                continue;
            }

            quantity = buy_node->order.quantity < sell_node->order.quantity
                           ? buy_node->order.quantity
                           : sell_node->order.quantity;
            price = sell_node->order.price;

            buy_node->order.quantity -= quantity;
            sell_node->order.quantity -= quantity;

            if (buy_node->order.quantity <= 0.0000001) {
                buy_node->order.active = 0;
            }
            if (sell_node->order.quantity <= 0.0000001) {
                sell_node->order.active = 0;
            }

            register_trade(exchange, portfolio, &buy_node->order, &sell_node->order, quantity, price);
            remove_filled_orders(exchange);
            trade_count++;
            matched = 1;
            break;
        }
    } while (matched);

    if (trade_count == 0) {
        printf("[INFO] Brak pasujacych zlecen.\n");
    } else {
        printf("[OK] Liczba zrealizowanych transakcji: %d\n", trade_count);
    }

    return trade_count;
}

/* Wyswietla liste transakcji zapisanych w pamieci programu. */
static void display_trades(const Exchange *exchange) {
    const Trade *trade = exchange->trades;

    printf("\nHISTORIA TRANSAKCJI\n");
    printf("--------------------------------------------------------------------------------\n");
    printf("%-4s %-19s %-8s %-6s %-6s %12s %12s\n",
           "ID", "CZAS", "SYMBOL", "BUY", "SELL", "CENA", "ILOSC");
    printf("--------------------------------------------------------------------------------\n");

    if (trade == NULL) {
        printf("Brak transakcji.\n");
    }

    while (trade != NULL) {
        printf("%-4d %-19s %-8s %-6d %-6d %12.2f %12.4f\n",
               trade->id,
               trade->timestamp,
               trade->symbol,
               trade->buy_order_id,
               trade->sell_order_id,
               trade->price,
               trade->quantity);
        trade = trade->next;
    }
    printf("--------------------------------------------------------------------------------\n\n");
}

/* Nadpisuje trades.csv cala aktualna historia transakcji. */
static void save_all_trades_to_csv(const Exchange *exchange) {
    FILE *file = fopen(TRADES_FILE, "w");
    const Trade *trade = exchange->trades;

    if (file == NULL) {
        printf("[BLAD] Nie mozna otworzyc %s do zapisu.\n", TRADES_FILE);
        return;
    }

    fprintf(file, "id,timestamp,symbol,buy_order_id,sell_order_id,price,quantity,total\n");
    while (trade != NULL) {
        fprintf(file, "%d,%s,%s,%d,%d,%.2f,%.8f,%.2f\n",
                trade->id,
                trade->timestamp,
                trade->symbol,
                trade->buy_order_id,
                trade->sell_order_id,
                trade->price,
                trade->quantity,
                trade->price * trade->quantity);
        trade = trade->next;
    }

    fclose(file);
    printf("[ZAPIS] Historia transakcji zapisana do %s.\n", TRADES_FILE);
}

static double simulate_price_change(double current_price) {
    double change = ((double)(rand() % 400) - 200.0) / 10000.0;
    return current_price * (1.0 + change);
}

/* Obsluguje opcje menu odpowiedzialna za losowa symulacje ceny. */
static void run_price_simulation(void) {
    char symbol[MAX_SYMBOL];
    double price;
    int ticks;

    if (!read_line("Symbol: ", symbol, sizeof(symbol)) || symbol[0] == '\0') {
        printf("[BLAD] Niepoprawny symbol.\n");
        return;
    }
    normalize_symbol(symbol);

    if (!read_double("Cena poczatkowa: ", &price) || price <= 0.0) {
        printf("[BLAD] Niepoprawna cena.\n");
        return;
    }

    if (!read_int("Liczba tickow: ", &ticks) || ticks <= 0) {
        printf("[BLAD] Niepoprawna liczba tickow.\n");
        return;
    }

    printf("\nSYMULACJA CENY %s\n", symbol);
    for (int i = 0; i < ticks; i++) {
        price = simulate_price_change(price);
        printf("Tick %d: %s = $%.2f\n", i + 1, symbol, price);
    }
    printf("\n");
}

/* Pobiera dane od uzytkownika i przekazuje je do add_order_dynamic. */
static void add_order_from_menu(Exchange *exchange) {
    char symbol[MAX_SYMBOL];
    int type_choice;
    double price;
    double quantity;
    OrderType type;

    if (!read_line("Symbol (np. BTC): ", symbol, sizeof(symbol)) || symbol[0] == '\0') {
        printf("[BLAD] Niepoprawny symbol.\n");
        return;
    }
    normalize_symbol(symbol);

    if (!read_int("Typ (1 = KUP, 2 = SPRZEDAJ): ", &type_choice) ||
        (type_choice != 1 && type_choice != 2)) {
        printf("[BLAD] Niepoprawny typ.\n");
        return;
    }
    type = type_choice == 1 ? BUY : SELL;

    if (!read_double("Cena USD: ", &price) || price <= 0.0) {
        printf("[BLAD] Niepoprawna cena.\n");
        return;
    }

    if (!read_double("Ilosc: ", &quantity) || quantity <= 0.0) {
        printf("[BLAD] Niepoprawna ilosc.\n");
        return;
    }

    add_order_dynamic(exchange, symbol, type, price, quantity);
}

static void print_menu(void) {
    printf("MENU\n");
    printf("1. Dodaj zlecenie\n");
    printf("2. Pokaz ksiege zlecen\n");
    printf("3. Dopasuj zlecenia\n");
    printf("4. Pokaz historie transakcji\n");
    printf("5. Zapisz historie do trades.csv\n");
    printf("6. Symuluj zmiane ceny\n");
    printf("7. Pokaz portfel\n");
    printf("8. Usun zlecenie\n");
    printf("0. Wyjscie\n");
}

/* Glowna petla menu. Kazda opcja wywoluje jedna funkcje programu. */
static void run_menu(Exchange *exchange, Portfolio *portfolio) {
    int choice;
    int running = 1;

    while (running) {
        clear_screen();
        print_menu();
        if (!read_int("Wybor: ", &choice)) {
            printf("[BLAD] Podaj liczbe.\n\n");
            wait_for_enter("Nacisnij Enter, aby kontynuowac...");
            continue;
        }

        clear_screen();
        switch (choice) {
            case 1:
                add_order_from_menu(exchange);
                break;
            case 2:
                display_order_book(exchange);
                break;
            case 3:
                match_orders(exchange, portfolio);
                break;
            case 4:
                display_trades(exchange);
                break;
            case 5:
                save_all_trades_to_csv(exchange);
                break;
            case 6:
                run_price_simulation();
                break;
            case 7:
                display_portfolio(portfolio);
                break;
            case 8: {
                int id;
                if (read_int("ID zlecenia do usuniecia: ", &id)) {
                    remove_order(exchange, id);
                } else {
                    printf("[BLAD] Niepoprawne ID.\n");
                }
                break;
            }
            case 0:
                running = 0;
                break;
            default:
                printf("[BLAD] Nieznana opcja.\n");
                break;
        }

        if (running) {
            printf("\n");
            wait_for_enter("Nacisnij Enter, aby wrocic do menu...");
        }
    }
}

/* Dane demonstracyjne pokazuja, ze program obsluguje wiecej niz 5 zlecen. */
static void seed_demo_data(Exchange *exchange) {
    add_order_dynamic(exchange, "BTC", BUY, 67500.00, 0.50);
    add_order_dynamic(exchange, "BTC", SELL, 68000.00, 0.30);
    add_order_dynamic(exchange, "ETH", BUY, 3200.00, 2.00);
    add_order_dynamic(exchange, "ETH", SELL, 3250.00, 1.50);
    add_order_dynamic(exchange, "BTC", BUY, 67800.00, 0.20);
    add_order_dynamic(exchange, "SOL", BUY, 145.00, 10.00);
    add_order_dynamic(exchange, "SOL", SELL, 144.50, 5.00);
    add_order_dynamic(exchange, "BTC", SELL, 67400.00, 0.25);
}

/* Zwalnia wszystkie wezly listy zlecen przed zakonczeniem programu. */
static void free_order_list(Exchange *exchange) {
    OrderNode *node = exchange->orders;

    while (node != NULL) {
        OrderNode *next = node->next;
        free(node);
        node = next;
    }

    exchange->orders = NULL;
    exchange->order_count = 0;
}

/* Zwalnia liste historii transakcji. */
static void free_trade_list(Exchange *exchange) {
    Trade *trade = exchange->trades;

    while (trade != NULL) {
        Trade *next = trade->next;
        free(trade);
        trade = next;
    }

    exchange->trades = NULL;
}

/* Zwalnia dynamiczna tablice pozycji portfela. */
static void free_portfolio(Portfolio *portfolio) {
    free(portfolio->positions);
    portfolio->positions = NULL;
    portfolio->count = 0;
    portfolio->capacity = 0;
}

int main(void) {
    Exchange exchange;
    Portfolio portfolio;

    srand((unsigned int)time(NULL));
    init_exchange(&exchange);
    init_portfolio(&portfolio);

    printf("CRYPTO EXCHANGE SIMULATOR v1.0\n");
    printf("Zlecenia: dynamiczna lista jednokierunkowa\n\n");

    /* Startowy scenariusz testowy: dodanie 8 zlecen, czyli wiecej niz limit wersji alfa. */
    seed_demo_data(&exchange);
    display_order_book(&exchange);
    match_orders(&exchange, &portfolio);
    display_order_book(&exchange);

    wait_for_enter("Nacisnij Enter, aby przejsc do menu...");
    run_menu(&exchange, &portfolio);

    save_all_trades_to_csv(&exchange);
    free_order_list(&exchange);
    free_trade_list(&exchange);
    free_portfolio(&portfolio);

    printf("Pamiec zwolniona poprawnie. Brak znanych wyciekow.\n");
    return 0;
}
