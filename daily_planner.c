
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_TASKS 200
#define TITLE_LEN 80
#define NOTE_LEN 160
#define FILE_NAME "tasks.txt"

typedef struct {
    int day;                    /* 1 = Monday, 7 = Sunday */
    int start_minutes;          /* minutes from 00:00 */
    int end_minutes;
    char title[TITLE_LEN];
    char note[NOTE_LEN];
} Task;

Task tasks[MAX_TASKS];
int task_count = 0;

const char *days[] = {
    "", "Monday", "Tuesday", "Wednesday", "Thursday",
    "Friday", "Saturday", "Sunday"
};

/* Read one line safely and remove the newline character. */
void read_line(const char *prompt, char *buffer, int size) {
    printf("%s", prompt);

    if (fgets(buffer, size, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }

    buffer[strcspn(buffer, "\n")] = '\0';
}

/* Read an integer. Returns -1 if the input is not a valid number. */
int read_number(const char *prompt) {
    char line[40];
    char *end;
    long value;

    read_line(prompt, line, sizeof(line));

    value = strtol(line, &end, 10);
    while (isspace((unsigned char)*end)) {
        end++;
    }

    if (line[0] == '\0' || *end != '\0') {
        return -1;
    }

    return (int)value;
}

/* Convert HH:MM to minutes. Returns 1 if valid, otherwise 0. */
int parse_time(const char *text, int *minutes) {
    int hour, minute;
    char extra;

    if (sscanf(text, "%d:%d%c", &hour, &minute, &extra) != 2) {
        return 0;
    }

    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return 0;
    }

    *minutes = hour * 60 + minute;
    return 1;
}

void print_time(int minutes) {
    printf("%02d:%02d", minutes / 60, minutes % 60);
}

/* Load saved tasks when the program starts. */
void load_tasks(void) {
    FILE *file = fopen(FILE_NAME, "r");
    char line[400];

    if (file == NULL) {
        return; /* The file will be created when the first task is saved. */
    }

    while (fgets(line, sizeof(line), file) != NULL && task_count < MAX_TASKS) {
        Task task;

        if (sscanf(line, "%d|%d|%d|%79[^|]|%159[^\n]",
                   &task.day,
                   &task.start_minutes,
                   &task.end_minutes,
                   task.title,
                   task.note) == 5) {
            if (task.day >= 1 && task.day <= 7 &&
                task.start_minutes >= 0 &&
                task.end_minutes <= 1440 &&
                task.start_minutes < task.end_minutes) {
                tasks[task_count++] = task;
            }
        }
    }

    fclose(file);
}

/* Save all tasks to a text file. */
void save_tasks(void) {
    FILE *file = fopen(FILE_NAME, "w");

    if (file == NULL) {
        printf("Error: could not save the file.\n");
        return;
    }

    for (int i = 0; i < task_count; i++) {
        fprintf(file, "%d|%d|%d|%s|%s\n",
                tasks[i].day,
                tasks[i].start_minutes,
                tasks[i].end_minutes,
                tasks[i].title,
                tasks[i].note);
    }

    fclose(file);
}

/* Check whether a new task overlaps another task on the same day. */
int has_time_conflict(int day, int start, int end) {
    for (int i = 0; i < task_count; i++) {
        if (tasks[i].day == day &&
            start < tasks[i].end_minutes &&
            end > tasks[i].start_minutes) {
            return 1;
        }
    }
    return 0;
}

void add_task(void) {
    char title[TITLE_LEN];
    char note[NOTE_LEN];
    char time_text[20];
    int day, start, end;

    if (task_count >= MAX_TASKS) {
        printf("\nThe planner is full. You cannot add more tasks.\n");
        return;
    }

    printf("\n--- ADD A TASK ---\n");
    printf("Days: 1-Monday, 2-Tuesday, 3-Wednesday, 4-Thursday,\n");
    printf("      5-Friday, 6-Saturday, 7-Sunday\n");

    day = read_number("Choose a day (1-7): ");
    if (day < 1 || day > 7) {
        printf("Invalid day.\n");
        return;
    }

    read_line("Start time (HH:MM): ", time_text, sizeof(time_text));
    if (!parse_time(time_text, &start)) {
        printf("Invalid start time. Example: 09:30\n");
        return;
    }

    read_line("End time (HH:MM): ", time_text, sizeof(time_text));
    if (!parse_time(time_text, &end) || end <= start) {
        printf("Invalid end time. It must be later than the start time.\n");
        return;
    }

    if (has_time_conflict(day, start, end)) {
        printf("Time conflict: another task is already planned for this time.\n");
        return;
    }

    read_line("Task title: ", title, sizeof(title));
    if (title[0] == '\0' || strchr(title, '|') != NULL) {
        printf("The title cannot be empty or contain the | character.\n");
        return;
    }

    read_line("Note (optional): ", note, sizeof(note));
    if (strchr(note, '|') != NULL) {
        printf("The note cannot contain the | character.\n");
        return;
    }

    tasks[task_count].day = day;
    tasks[task_count].start_minutes = start;
    tasks[task_count].end_minutes = end;
    strcpy(tasks[task_count].title, title);
    strcpy(tasks[task_count].note, note);
    task_count++;

    save_tasks();
    printf("Task added and saved successfully!\n");
}

void print_task(int index) {
    printf("%2d. ", index + 1);
    print_time(tasks[index].start_minutes);
    printf(" - ");
    print_time(tasks[index].end_minutes);
    printf(" | %s", tasks[index].title);

    if (tasks[index].note[0] != '\0') {
        printf(" | Note: %s", tasks[index].note);
    }
    printf("\n");
}

void view_schedule(void) {
    int day;
    int found = 0;

    printf("\n--- WEEKLY SCHEDULE ---\n");

    for (int d = 1; d <= 7; d++) {
        printf("\n%s\n", days[d]);
        printf("------------------------------\n");

        found = 0;
        for (int i = 0; i < task_count; i++) {
            if (tasks[i].day == d) {
                print_task(i);
                found = 1;
            }
        }

        if (!found) {
            printf("No tasks planned.\n");
        }
    }

    (void)day;
}

void view_one_day(void) {
    int day;
    int found = 0;

    printf("\n--- VIEW ONE DAY ---\n");
    day = read_number("Enter day (1-Monday ... 7-Sunday): ");

    if (day < 1 || day > 7) {
        printf("Invalid day.\n");
        return;
    }

    printf("\n%s\n", days[day]);
    printf("------------------------------\n");

    for (int i = 0; i < task_count; i++) {
        if (tasks[i].day == day) {
            print_task(i);
            found = 1;
        }
    }

    if (!found) {
        printf("No tasks planned for this day.\n");
    }
}

void search_tasks(void) {
    char keyword[TITLE_LEN];
    int found = 0;

    printf("\n--- SEARCH TASKS ---\n");
    read_line("Enter a word from the task title: ", keyword, sizeof(keyword));

    if (keyword[0] == '\0') {
        printf("Search word cannot be empty.\n");
        return;
    }

    for (int i = 0; i < task_count; i++) {
        if (strstr(tasks[i].title, keyword) != NULL) {
            printf("%s: ", days[tasks[i].day]);
            print_task(i);
            found = 1;
        }
    }

    if (!found) {
        printf("No matching tasks found.\n");
    }
}

void delete_task(void) {
    int number;

    printf("\n--- DELETE A TASK ---\n");

    if (task_count == 0) {
        printf("There are no tasks to delete.\n");
        return;
    }

    view_schedule();
    number = read_number("\nEnter the task number shown in the schedule: ");

    if (number < 1 || number > task_count) {
        printf("Invalid task number.\n");
        return;
    }

    for (int i = number - 1; i < task_count - 1; i++) {
        tasks[i] = tasks[i + 1];
    }

    task_count--;
    save_tasks();
    printf("Task deleted successfully.\n");
}

void show_menu(void) {
    printf("\n=================================\n");
    printf("          DAILY PLANNER\n");
    printf("=================================\n");
    printf("1. Add a task\n");
    printf("2. View weekly schedule\n");
    printf("3. View one day\n");
    printf("4. Search tasks\n");
    printf("5. Delete a task\n");
    printf("0. Save and exit\n");
    printf("---------------------------------\n");
}

int main(void) {
    int choice;

    load_tasks();

    printf("Welcome to Daily Planner!\n");
    printf("Loaded tasks: %d\n", task_count);

    do {
        show_menu();
        choice = read_number("Choose an option: ");

        switch (choice) {
            case 1:
                add_task();
                break;
            case 2:
                view_schedule();
                break;
            case 3:
                view_one_day();
                break;
            case 4:
                search_tasks();
                break;
            case 5:
                delete_task();
                break;
            case 0:
                save_tasks();
                printf("Your schedule has been saved. Goodbye!\n");
                break;
            default:
                printf("Invalid option. Please choose 0-5.\n");
        }
    } while (choice != 0);

    return 0;
}
