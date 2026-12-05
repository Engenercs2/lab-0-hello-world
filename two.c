#include <stdio.h>
#include <stdbool.h>
#include <windows.h>

#define INVENTORY_SIZE   10
#define HOURS_PER_DAY    24
#define INITIAL_DAY      1
#define INITIAL_HOUR     8

static void clear_stdin(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

int main(void)
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    int current_day  = INITIAL_DAY;
    int current_hour = INITIAL_HOUR;
    int inventory[INVENTORY_SIZE] = {0};

    do
    {
        char command;
        printf("Команда: ");
        
        if (scanf(" %c", &command) != 1)
            break;

        switch (command)
        {
            case '0':
                return 0;

            case '1':
                printf("Текущее время: День %d, %d:00\n",
                       current_day, current_hour);
                break;

            case '2':
            {
                int count_of_hours;
                printf("Сколько времени вы хотите проработать: ");
                if (scanf("%d", &count_of_hours) != 1 || count_of_hours < 0)
                {
                    printf("Некорректное количество часов\n");
                    clear_stdin();
                    break;
                }

                current_hour += count_of_hours;
                current_day  += current_hour / HOURS_PER_DAY;
                current_hour  = current_hour % HOURS_PER_DAY;
                break;
            }

            case '3':
                for (int i = 0; i < INVENTORY_SIZE; i++)
                    printf("Слот %d: %d\n", i + 1, inventory[i]);
                break;

            case '4':
            {
                int index;
                printf("Индекс: ");
                if (scanf("%d", &index) != 1
                    || index < 0 || index >= INVENTORY_SIZE)
                {
                    printf("Индекс должен быть от 0 до %d!\n",
                           INVENTORY_SIZE - 1);
                    clear_stdin();
                    break;
                }

                int id;
                printf("ID: ");
                if (scanf("%d", &id) != 1)
                {
                    printf("Ошибка ввода\n");
                    clear_stdin();
                    break;
                }

                inventory[index] = id;
                break;
            }

            case '5':
            {
                int index;
                printf("Индекс: ");
                if (scanf("%d", &index) != 1
                    || index < 0 || index >= INVENTORY_SIZE)
                {
                    printf("Индекс должен быть от 0 до %d!\n",
                           INVENTORY_SIZE - 1);
                    clear_stdin();
                    break;
                }

                inventory[index] = 0;
                break;
            }

            case '6':
            {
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

                for (int i = 1; i < INVENTORY_SIZE; ++i) {
                    if (counters[i] > max_val) {
                        max_val = counters[i];
                        max_idx = i;
                    }
                }

                printf("ID: %d, количество занимаемых слотов: %d\n",
                    inventory[max_idx], max_val);
                break;
            }

            default:
                printf("Неизвестная команда: '%c'\n", command);
                break;
        }
    }
    while (true);

    return 0;
}
