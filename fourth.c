#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define INVENTORY_SIZE 10
#define MAX_ITEMS 10
#define MAX_NAME_LEN 32
#define HOURS_PER_DAY 24
#define INITIAL_DAY 1
#define INITIAL_HOUR 8
#define MAX_LINE_LEN 1024

#define MIN_MAP_SIZE 5
#define MAX_MAP_SIZE 30
#define PERCENT 100
#define OBSTACLE_CHANCE_MIN 15
#define OBSTACLE_CHANCE_MAX 30
#define TRAP_CHANCE_MIN 5
#define TRAP_CHANCE_MAX 10
#define FOG_RADIUS 4

typedef struct {
    char **tiles;
    char **traps;
    int width;
    int height;
    int hero_x;
    int hero_y;
    int stair_up_x;
    int stair_up_y;
    int stair_down_x;
    int stair_down_y;
    int depth;
    bool has_up_stair;
    bool running;
} GameMap;

void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    printf("\033[H\033[J");
#endif
}

void wait_for_enter(void) {
    printf("Нажмите Enter для продолжения...");
    clear_stdin();
    getchar();
}

void ask_name(char name[MAX_NAME_LEN]) {
    printf("Введите имя: ");
    if (scanf("%31s", name) != 1) {
        printf("Ошибка ввода\n");
        clear_stdin();
        name[0] = '\0'; 
        return;
    }
    printf("Здравствуй, %s!\n", name);
}

void look_at_the_clock(int current_day, int current_hour) {
    printf("Текущее время: День %d, %d:00\n", current_day, current_hour);
}

void skip_time(int *current_day, int *current_hour) {
    int count_of_hours;
    printf("Сколько времени вы хотите проработать: ");
    if (scanf("%d", &count_of_hours) != 1) {
        printf("Ошибка: нужно целое число\n");
        clear_stdin();
        return;
    }
    if (count_of_hours < 0) {
        printf("Количество часов не может быть отрицательным\n");
        return;
    }
    *current_hour += count_of_hours;
    *current_day += *current_hour / HOURS_PER_DAY;
    *current_hour = *current_hour % HOURS_PER_DAY;
}

void view_inventory(const int *inventory, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        printf("Слот %d: [%d] %s\n", i + 1, id, item_names[id]);
    }
}

void place_item_in_the_slot(int *inventory) {
    int index;
    int id;
    printf("Индекс: ");
    if (scanf("%d", &index) != 1 || index < 0 || index >= INVENTORY_SIZE) {
        printf("Индекс должен быть от 0 до %d!\n", INVENTORY_SIZE - 1);
        clear_stdin();
        return;
    }
    printf("ID: ");
    if (scanf("%d", &id) != 1) {
        printf("Ошибка: нужно целое число\n");
        clear_stdin();
        return;
    }
    inventory[index] = id;
}

void discard_item(int *inventory) {
    int index;
    printf("Индекс: ");
    if (scanf("%d", &index) != 1 || index < 0 || index >= INVENTORY_SIZE) {
        printf("Индекс должен быть от 0 до %d!\n", INVENTORY_SIZE - 1);
        clear_stdin();
        return;
    }
    inventory[index] = 0;
}

void lovely_item(int *inventory) {
    int counters[INVENTORY_SIZE] = {0};
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int item = inventory[i];
        int counter = 0;
        for (int j = 0; j < INVENTORY_SIZE; j++) {
            if (inventory[j] == item && inventory[j] != 0) {
                counter += 1;
            }
        }
        counters[i] = counter;
    }
    int max_val = counters[0];
    int max_idx = 0;
    for (int i = 1; i < INVENTORY_SIZE; i++) {
        if (counters[i] > max_val) {
            max_val = counters[i];
            max_idx = i;
        }
    }
    if (max_val == 0) {
        printf("Инвентарь пуст\n");
        return;
    }
    printf("ID: %d, количество занимаемых слотов: %d\n", inventory[max_idx], max_val);
}

void search(const int *inventory, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    char search_name[MAX_NAME_LEN];
    printf("Введите название предмета для поиска: ");
    if (scanf("%31s", search_name) != 1) {
        printf("Ошибка ввода\n");
        clear_stdin();
        return;
    }
    int target_id = -1; 
    for (int i = 0; i < MAX_ITEMS; i++) {
        if (strcmp(search_name, item_names[i]) == 0) {
            target_id = i; 
            break;         
        }
    }
    if (target_id == -1) {
        printf("Предмета с названием '%s' нет в каталоге.\n", search_name);
        return;
    }
    int found = 0; 
    printf("Предмет '%s' (ID: %d) находится в слотах: ", search_name, target_id);
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        if (inventory[i] == target_id) {
            printf("%d ", i + 1); 
            found = 1;           
        }
    }
    printf("\n"); 
    if (!found) {
        printf("Но в инвентаре сейчас нет ни одного '%s'.\n", search_name);
    }
}

static const char *default_names[MAX_ITEMS] = {
    "Пусто", "Дерево", "Камень", "Семена_пшеницы", "Железная_руда", "Уголь", "Земля", "Песок", "Вода", "Алмаз"
};

int load_items(const char *filename, char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    for (int i = 0; i < MAX_ITEMS; i++) {
        strncpy(item_names[i], default_names[i], MAX_NAME_LEN - 1);
        item_names[i][MAX_NAME_LEN - 1] = '\0';
    }
    FILE *f = fopen(filename, "r");
    if (!f) {
        printf("[Внимание] Файл %s не найден. Используются названия по умолчанию.\n", filename);
        return 0;
    }
    int id;
    char name[MAX_NAME_LEN];
    int loaded_count = 0;
    while (fscanf(f, "%d %31s", &id, name) == 2) {
        if (id >= 0 && id < MAX_ITEMS) {
            strncpy(item_names[id], name, MAX_NAME_LEN - 1);
            item_names[id][MAX_NAME_LEN - 1] = '\0';
            loaded_count++;
        }
    }
    fclose(f);
    if (loaded_count == 0) {
        printf("[Внимание] Файл %s пуст или имеет неверный формат. Используются значения по умолчанию.\n", filename);
        return 0;
    }
    return 1;
}

void write_diary(const char *player_name, int current_day, int current_hour, const int *inventory, const char item_names[MAX_ITEMS][MAX_NAME_LEN]) {
    FILE *file = fopen("diary.txt", "a");
    if (file == NULL) {
        printf("Ошибка: не удалось открыть diary.txt для записи!\n");
        return;
    }
    fprintf(file, "========================================\n");
    fprintf(file, "Фермер: %s\n", player_name);
    fprintf(file, "Время: День %d, %d:00\n", current_day, current_hour);
    fprintf(file, "Инвентарь:\n");
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        fprintf(file, "  Слот %d: %s\n", i + 1, item_names[id]);
    }
    fprintf(file, "========================================\n\n");
    fclose(file);
    printf("Состояние успешно записано в дневник (diary.txt)!\n");
}

const char* find_case_insensitive(const char *haystack, const char *needle) {
    if (!*needle) return haystack;
    for (; *haystack; ++haystack) {
        if (tolower((unsigned char)*haystack) == tolower((unsigned char)*needle)) {
            const char *h = haystack;
            const char *n = needle;
            while (*h && *n && tolower((unsigned char)*h) == tolower((unsigned char)*n)) {
                h++; n++;
            }
            if (!*n) return haystack;
        }
    }
    return NULL;
}

void decipher_old_records(void) {
    char search_word[MAX_LINE_LEN];
    printf("Введите поисковое слово: ");
    if (scanf("%1023s", search_word) != 1) {
        printf("Ошибка ввода\n");
        return;
    }
    FILE *fin = fopen("input.txt", "r");
    if (fin == NULL) {
        printf("Ошибка: не удалось открыть input.txt\n");
        return;
    }
    FILE *fout = fopen("output.txt", "w");
    if (fout == NULL) {
        printf("Ошибка: не удалось открыть output.txt для записи\n");
        fclose(fin);
        return;
    }
    char line[MAX_LINE_LEN];
    char result[MAX_LINE_LEN * 2]; 
    int line_number = 1;
    int found_count = 0;
    while (fgets(line, sizeof(line), fin)) {
        line[strcspn(line, "\n")] = 0;
        char *pos = line;
        char *match;
        int line_modified = 0;
        result[0] = '\0';
        while ((match = (char*)find_case_insensitive(pos, search_word)) != NULL) {
            strncat(result, pos, match - pos);
            strcat(result, "[");
            strncat(result, match, strlen(search_word));
            strcat(result, "]");
            pos = match + strlen(search_word);
            line_modified = 1;
        }
        strcat(result, pos);
        if (line_modified) {
            fprintf(fout, "%d. %s\n", line_number, result);
            found_count++;
        }
        line_number++;
    }
    fclose(fin);
    fclose(fout);
    if (found_count > 0) {
        printf("Найдено %d строк(и). Результат сохранён в output.txt\n", found_count);
    } else {
        printf("Совпадений не найдено. output.txt пуст.\n");
    }
}

void free_map(GameMap *g) {
    if (g->tiles) {
        for (int i = 0; i < g->height; i++) {
            free(g->tiles[i]);
        }
        free(g->tiles);
        g->tiles = NULL;
    }
    if (g->traps) {
        for (int i = 0; i < g->height; i++) {
            free(g->traps[i]);
        }
        free(g->traps);
        g->traps = NULL;
    }
}

bool generate_floor(GameMap *g, bool has_up) {
    free_map(g);

    g->width = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
    g->height = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
    g->has_up_stair = has_up;

    g->tiles = malloc(g->height * sizeof(char*));
    g->traps = malloc(g->height * sizeof(char*));
    if (!g->tiles || !g->traps) return false;

    for (int i = 0; i < g->height; i++) {
        g->tiles[i] = malloc(g->width * sizeof(char));
        g->traps[i] = malloc(g->width * sizeof(char));
        if (!g->tiles[i] || !g->traps[i]) return false;

        for (int j = 0; j < g->width; j++) {
            if (i == 0 || i == g->height - 1 || j == 0 || j == g->width - 1) {
                g->tiles[i][j] = '#';
                g->traps[i][j] = '#';
            } else {
                int obs_chance = rand() % (OBSTACLE_CHANCE_MAX - OBSTACLE_CHANCE_MIN + 1) + OBSTACLE_CHANCE_MIN;
                int r = rand() % PERCENT;
                if (r < obs_chance / 2) {
                    g->tiles[i][j] = 'T';
                } else if (r < obs_chance) {
                    g->tiles[i][j] = 'R';
                } else {
                    g->tiles[i][j] = '.';
                }

                int trap_chance = rand() % (TRAP_CHANCE_MAX - TRAP_CHANCE_MIN + 1) + TRAP_CHANCE_MIN;
                if (g->tiles[i][j] == '.' && (rand() % PERCENT < trap_chance)) {
                    g->traps[i][j] = 't';
                } else {
                    g->traps[i][j] = '.';
                }
            }
        }
    }

    do {
        g->hero_x = rand() % (g->width - 2) + 1;
        g->hero_y = rand() % (g->height - 2) + 1;
    } while (g->tiles[g->hero_y][g->hero_x] != '.');

    do {
        g->stair_down_x = rand() % (g->width - 2) + 1;
        g->stair_down_y = rand() % (g->height - 2) + 1;
    } while (g->tiles[g->stair_down_y][g->stair_down_x] != '.' || 
            (g->stair_down_x == g->hero_x && g->stair_down_y == g->hero_y));

    g->tiles[g->stair_down_y][g->stair_down_x] = 'D';

    if (g->has_up_stair) {
        int placed = 0;
        int dirs[4][2] = {{0,1},{1,0},{0,-1},{-1,0}};
        for (int k = 0; k < 4; k++) {
            int nx = g->hero_x + dirs[k][0];
            int ny = g->hero_y + dirs[k][1];
            if (g->tiles[ny][nx] == '.') {
                g->tiles[ny][nx] = 'U';
                g->stair_up_x = nx; 
                g->stair_up_y = ny;
                placed = 1; 
                break;
            }
        }
        if (!placed) {
            int nx = g->hero_x + 1; 
            if (nx >= g->width - 1) nx = g->hero_x - 1;
            g->tiles[g->hero_y][nx] = 'U';
            g->stair_up_x = nx; 
            g->stair_up_y = g->hero_y;
        }
    } else {
        g->stair_up_x = -1; 
        g->stair_up_y = -1;
    }
    return true;
}

void print_map(const GameMap *g) {
    for (int i = 0; i < g->height; i++) {
        for (int j = 0; j < g->width; j++) {
            int dx = j - g->hero_x;
            int dy = i - g->hero_y;
            if (dx * dx + dy * dy <= FOG_RADIUS * FOG_RADIUS) {
                if (i == g->hero_y && j == g->hero_x) {
                    printf("@");
                } else {
                    printf("%c", g->tiles[i][j]);
                }
            } else {
                printf("?");
            }
        }
        printf("\n");
    }
}

void handle_movement(GameMap *g, int dx, int dy) {
    int nx = g->hero_x + dx;
    int ny = g->hero_y + dy;

    if (nx < 0 || nx >= g->width || ny < 0 || ny >= g->height) return;

    char target = g->tiles[ny][nx];
    if (target == '#' || target == 'T' || target == 'R') {
        printf("Путь заблокирован!\n");
        wait_for_enter();
        return;
    }

    g->hero_x = nx;
    g->hero_y = ny;

    if (target == 'D') {
        printf("Вы спускаетесь ниже...\n");
        g->depth++;
        if (!generate_floor(g, true)) {
            printf("Ошибка выделения памяти!\n");
            g->running = false;
        } else {
            wait_for_enter();
        }
    } else if (g->traps[ny][nx] == 't') {
        g->traps[ny][nx] = ',';
        g->tiles[ny][nx] = ',';
        printf("Осторожно, скрипучий пол!\n");
        wait_for_enter();
    } else if (g->traps[ny][nx] == ',') {
        if (rand() % 2 == 0) {
            printf("Пол скрипит!\n");
            wait_for_enter();
        } else {
            printf("Пол с треском проломился! Вы падаете...\n");
            g->depth++;
            if (!generate_floor(g, false)) {
                printf("Ошибка выделения памяти!\n");
                g->running = false;
            } else {
                wait_for_enter();
            }
        }
    }
}

void run_adventure(void) {
    GameMap g = {0};
    g.depth = 1;
    g.running = true;
    srand((unsigned int)time(NULL));

    if (!generate_floor(&g, true)) {
        printf("Ошибка создания карты!\n");
        free_map(&g);
        return;
    }

    while (g.running) {
        clear_screen();
        printf("Этаж: %d\n", g.depth);
        print_map(&g);
        printf("W - вверх, A - влево, S - вниз, D - вправо, Q - выйти\n");
        printf("Команда: ");
        
        char cmd[10];
        if (scanf("%9s", cmd) != 1) {
            clear_stdin();
            break;
        }
        char c = (char)tolower((unsigned char)cmd[0]);

        if (c == 'q') {
            if (g.hero_x == g.stair_up_x && g.hero_y == g.stair_up_y) {
                printf("Вы выбрались из подземелья!\n");
                wait_for_enter();
                g.running = false;
            } else if (g.stair_up_x == -1) {
                printf("Вы на дне! Лестницы наверх нет.\n");
                wait_for_enter();
            } else {
                printf("Выход только на лестнице вверх (U)!\n");
                wait_for_enter();
            }
            continue;
        }

        if (c == 'w') handle_movement(&g, 0, -1);
        else if (c == 's') handle_movement(&g, 0, 1);
        else if (c == 'a') handle_movement(&g, -1, 0);
        else if (c == 'd') handle_movement(&g, 1, 0);
    }

    free_map(&g);
}

void start(void) {
    int current_day = INITIAL_DAY;
    int current_hour = INITIAL_HOUR;
    int inventory[INVENTORY_SIZE] = {0};
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    char player_name[MAX_NAME_LEN];
    
    ask_name(player_name);
    load_items("items.txt", item_names);

    do {
        char command[10];
        printf("Команда: ");

        if (scanf("%9s", command) != 1) {
            clear_stdin();
            break;
        }

        if (strcmp(command, "10") == 0) {
            run_adventure();
            continue;
        }

        char cmd = command[0];

        switch (cmd) {
            case '0': return;
            case '1': look_at_the_clock(current_day, current_hour); break;
            case '2': skip_time(&current_day, &current_hour); break;
            case '3': view_inventory(inventory, item_names); break;
            case '4': place_item_in_the_slot(inventory); break;
            case '5': discard_item(inventory); break;
            case '6': lovely_item(inventory); break;
            case '7': search(inventory, item_names); break;
            case '8': write_diary(player_name, current_day, current_hour, inventory, item_names); break;
            case '9': decipher_old_records(); break;
            default: printf("Неизвестная команда: '%s'\n", command); break;
        }
    } while (true);
}

int main(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    start();
    return 0;
}
