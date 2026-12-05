#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdlib.h>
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

void clear_stdin(void){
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

void ask_name(char name[MAX_NAME_LEN]){
    printf("Введите имя: ");

    if (scanf("%31s", name) != 1) {
        printf("Ошибка ввода\n");
        clear_stdin();
        name[0] = '\0'; 
        return;
    }

    printf("Здравствуй, %s!\n", name);
}

void look_at_the_clock(int current_day, int current_hour){
    printf("Текущее время: День %d, %d:00\n", current_day, current_hour);
}

void skip_time(int *current_day, int *current_hour){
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
    *current_day  += *current_hour / HOURS_PER_DAY;
    *current_hour  = *current_hour % HOURS_PER_DAY;
}

void view_inventory(const int *inventory, const char item_names[MAX_ITEMS][MAX_NAME_LEN]){
    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        printf("Слот %d: [%d] %s\n", i + 1, id, item_names[id]);
    }
}

void place_item_in_the_slot(int *inventory){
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

void discard_item(int *inventory){
    int index;

    printf("Индекс: ");
    if (scanf("%d", &index) != 1 || index < 0 || index >= INVENTORY_SIZE) {
        printf("Индекс должен быть от 0 до %d!\n", INVENTORY_SIZE - 1);
        clear_stdin();
        return;
    }

    inventory[index] = 0;
}

void lovely_item(int *inventory){
    int counters[INVENTORY_SIZE] = {0};

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int item = inventory[i];
        int counter = 0;

        for (int j = 0; j < INVENTORY_SIZE; j++) {
            if (inventory[j] == item && inventory[j] != 0)
                counter += 1;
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

    printf("ID: %d, количество занимаемых слотов: %d\n",
           inventory[max_idx], max_val);
}

void search(const int *inventory, const char item_names[MAX_ITEMS][MAX_NAME_LEN]){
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
    "Пусто",
    "Дерево",
    "Камень",
    "Семена_пшеницы",
    "Железная_руда",
    "Уголь",
    "Земля",
    "Песок",
    "Вода",
    "Алмаз"
};

int load_items(const char *filename, char item_names[MAX_ITEMS][MAX_NAME_LEN])
{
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

void write_diary(const char *player_name, 
                 int current_day, int current_hour, 
                 const int *inventory, 
                 const char item_names[MAX_ITEMS][MAX_NAME_LEN]) 
{
    FILE *file = fopen("diary.txt", "a");
    
    if (file == NULL) {
        printf("Ошибка: не удалось открыть diary.txt для записи!\n");
        return;
    }

    printf("========================================\n");
    printf("Фермер: %s\n", player_name);
    printf("Время: День %d, %d:00\n", current_day, current_hour);
    printf("Инвентарь:\n");

    for (int i = 0; i < INVENTORY_SIZE; i++) {
        int id = inventory[i];
        printf("  Слот %d: %s\n", i + 1, item_names[id]);
    }
    
    printf("========================================\n\n");
    
    printf("Состояние успешно записано в дневник (diary.txt)!\n");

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
                h++;
                n++;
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

void free_floor(char **map, char **traps, int h) {
    for (int i = 0; i < h; i++) {
        free(map[i]);
        free(traps[i]);
    }
    free(map);
    free(traps);
}

void generate_floor(int depth, bool has_up_stair, char ***map, char ***traps, int *w, int *h, int *hx, int *hy, int *ux, int *uy, int *dx, int *dy) {
    *w = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
    *h = rand() % (MAX_MAP_SIZE - MIN_MAP_SIZE + 1) + MIN_MAP_SIZE;
    
    *map = malloc(*h * sizeof(char*));
    *traps = malloc(*h * sizeof(char*));
    
    for (int i = 0; i < *h; i++) {
        (*map)[i] = malloc(*w * sizeof(char));
        (*traps)[i] = malloc(*w * sizeof(char));
        for (int j = 0; j < *w; j++) {
            if (i == 0 || i == *h - 1 || j == 0 || j == *w - 1) {
                (*map)[i][j] = '#';
                (*traps)[i][j] = '#';
            } else {
                int r = rand() % 100;
                if (r < 15) (*map)[i][j] = 'T';
                else if (r < 30) (*map)[i][j] = 'R';
                else (*map)[i][j] = '.';
                
                (*traps)[i][j] = ((*map)[i][j] == '.' && (rand() % 100 < 8)) ? 't' : '.';
            }
        }
    }

    do {
        *hx = rand() % (*w - 2) + 1;
        *hy = rand() % (*h - 2) + 1;
    } while ((*map)[*hy][*hx] != '.');

    do {
        *dx = rand() % (*w - 2) + 1;
        *dy = rand() % (*h - 2) + 1;
    } while ((*map)[*dy][*dx] != '.' || (*dx == *hx && *dy == *hy));
    
    (*map)[*dy][*dx] = 'D';

    if (has_up_stair) {
        int placed = 0;
        int dirs[4][2] = {{0,1},{1,0},{0,-1},{-1,0}};
        for (int k = 0; k < 4; k++) {
            int nx = *hx + dirs[k][0];
            int ny = *hy + dirs[k][1];
            if ((*map)[ny][nx] == '.') {
                (*map)[ny][nx] = 'U';
                *ux = nx; 
                *uy = ny;
                placed = 1; 
                break;
            }
        }
        if (!placed) {
            int nx = *hx + 1; 
            if (nx >= *w - 1) nx = *hx - 1;
            (*map)[*hy][nx] = 'U';
            *ux = nx; 
            *uy = *hy;
        }
    } else {
        *ux = -1; 
        *uy = -1;
    }
}

void print_floor(char **map, int w, int h, int hx, int hy) {
    int radius = 4;
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            int dx = j - hx;
            int dy = i - hy;
            if (dx*dx + dy*dy <= radius*radius) {
                if (i == hy && j == hx) printf("@");
                else printf("%c", map[i][j]);
            } else {
                printf("?");
            }
        }
        printf("\n");
    }
}

void adventure(void) {
    char **map = NULL, **traps = NULL;
    int w = 0, h = 0, hx = 0, hy = 0, ux = -1, uy = -1, dx = 0, dy = 0;
    int depth = 1;
    bool has_up = true;
    
    srand((unsigned int)time(NULL));
    generate_floor(depth, has_up, &map, &traps, &w, &h, &hx, &hy, &ux, &uy, &dx, &dy);

    while (true) {
        clear_screen();
        printf("Этаж: %d\n", depth);
        print_floor(map, w, h, hx, hy);
        printf("W - вверх, A - влево, S - вниз, D - вправо, Q - выйти\n");
        printf("Команда: ");
        
        char cmd[10];
        if (scanf("%9s", cmd) != 1) break;
        char c = (char)tolower((unsigned char)cmd[0]);
        
        if (c == 'q') {
            if (hx == ux && hy == uy) {
                printf("Вы выбрались из подземелья!\n");
                free_floor(map, traps, h);
                printf("Нажмите Enter для продолжения...");
                clear_stdin();
                getchar();
                break;
            } else if (ux == -1) {
                printf("Вы на дне! Лестницы наверх нет.\n");
            } else {
                printf("Выход только на лестнице вверх (U)!\n");
            }
            printf("Нажмите Enter для продолжения...");
            clear_stdin();
            getchar();
            continue;
        }

        int nx = hx, ny = hy;
        if (c == 'w') ny--;
        else if (c == 's') ny++;
        else if (c == 'a') nx--;
        else if (c == 'd') nx++;
        else continue;

        if (map[ny][nx] == '#' || map[ny][nx] == 'T' || map[ny][nx] == 'R') {
            printf("Путь заблокирован!\n");
            printf("Нажмите Enter для продолжения...");
            clear_stdin();
            getchar();
            continue;
        }

        hx = nx; 
        hy = ny;

        if (map[hy][hx] == 'D') {
            printf("Вы спускаетесь ниже...\n");
            free_floor(map, traps, h);
            depth++;
            has_up = true;
            generate_floor(depth, has_up, &map, &traps, &w, &h, &hx, &hy, &ux, &uy, &dx, &dy);
            printf("Нажмите Enter для продолжения...");
            clear_stdin();
            getchar();
        } else if (traps[hy][hx] == 't') {
            traps[hy][hx] = ',';
            map[hy][hx] = ',';
            printf("Осторожно, скрипучий пол!\n");
            printf("Нажмите Enter для продолжения...");
            clear_stdin();
            getchar();
        } else if (traps[hy][hx] == ',') {
            if (rand() % 2 == 0) {
                printf("Пол скрипит!\n");
                printf("Нажмите Enter для продолжения...");
                clear_stdin();
                getchar();
            } else {
                printf("Пол с треском проломился! Вы падаете...\n");
                free_floor(map, traps, h);
                depth++;
                has_up = false;
                generate_floor(depth, has_up, &map, &traps, &w, &h, &hx, &hy, &ux, &uy, &dx, &dy);
                printf("Нажмите Enter для продолжения...");
                clear_stdin();
                getchar();
            }
        }
    }
}

void start(void){
    int current_day  = INITIAL_DAY;
    int current_hour = INITIAL_HOUR;
    int inventory[INVENTORY_SIZE] = {0};
    char item_names[MAX_ITEMS][MAX_NAME_LEN];
    char player_name[MAX_NAME_LEN];
    ask_name(player_name);

    load_items("items.txt", item_names);

    do
    {
        char command[10];
        printf("Команда: ");

        if (scanf("%9s", command) != 1) {
            clear_stdin();
            break;
        }

        if (strcmp(command, "10") == 0) {
            adventure();
            continue;
        }

        char cmd = command[0];

        switch (cmd)
        {
            case '0':
                return;

            case '1':
                look_at_the_clock(current_day, current_hour);
                break;

            case '2':
                skip_time(&current_day, &current_hour);
                break;

            case '3':
                view_inventory(inventory, item_names);
                break;

            case '4':
                place_item_in_the_slot(inventory);
                break;

            case '5':
                discard_item(inventory);
                break;

            case '6':
                lovely_item(inventory);
                break;

            case '7':
                search(inventory, item_names);
                break;

            case '8':
                write_diary(player_name, current_day, current_hour, inventory, item_names);
                break;

            case '9':
                decipher_old_records();
                break;

            default:
                printf("Неизвестная команда: '%s'\n", command);
                break;
        }
    }
    while (true);
}

int main(void){
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    #endif

    start();

    return 0;
}
