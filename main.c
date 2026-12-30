#include <stdio.h>
#include <string.h>
#include <stdlib.h>

struct Expense {
    float amount;
    char category[30];
    char date[15];
    char note[100];
};

float budget = 0;

void removeNewline(char text[]) {
    text[strcspn(text, "\n")] = '\0';
}


int readExpense(FILE *file, struct Expense *e)
{
    char line[256];

    while (fgets(line, sizeof(line), file) != NULL)
    {
        /* First try the new pipe-separated format */
        if (sscanf(line, "%f|%29[^|]|%14[^|]|%99[^\n]",
                   &e->amount, e->category, e->date, e->note) == 4)
        {
            return 1;
        }

        /* Then try the older space-separated format */
        if (sscanf(line, "%f %29s %14s %99[^\n]",
                   &e->amount, e->category, e->date, e->note) == 4)
        {
            return 1;
        }
    }

    return 0;
}


int main(void) {
    int choice = 0;
    struct Expense e;

    while (choice != 7) {
        printf("\n====================================\n");
        printf("          FINGUARD\n");
        printf("     Personal Finance Tracker\n");
        printf("====================================\n");
        printf("1. Add Expense\n");
        printf("2. View Expenses\n");
        printf("3. Set Budget\n");
        printf("4. Check Budget\n");
        printf("5. Search Expense\n");
        printf("6. Monthly Report\n");
        printf("7. Exit\n");
        printf("\nEnter your choice: ");

        if (scanf("%d", &choice) != 1) {
            printf("Please enter a number from 1 to 7.\n");
            while (getchar() != '\n');
            continue;
        }
        getchar();

        if (choice == 1) {
            FILE *file = fopen("expenses.txt", "a");

            if (file == NULL) {
                printf("Could not open expenses.txt\n");
                continue;
            }

            printf("Enter amount: ");
            if (scanf("%f", &e.amount) != 1 || e.amount <= 0) {
                printf("Invalid amount!\n");
                while (getchar() != '\n');
                fclose(file);
                continue;
            }
            getchar();

            printf("Enter category (one word, e.g. Food): ");
            fgets(e.category, sizeof(e.category), stdin);
            removeNewline(e.category);

            printf("Enter date (DD/MM/YYYY): ");
            fgets(e.date, sizeof(e.date), stdin);
            removeNewline(e.date);

            printf("Enter note: ");
            fgets(e.note, sizeof(e.note), stdin);
            removeNewline(e.note);

            fprintf(file, "%.2f|%s|%s|%s\n",
                    e.amount, e.category, e.date, e.note);
            fclose(file);

            printf("Expense saved successfully!\n");
        }
        else if (choice == 2 || choice == 4 ||
                 choice == 5 || choice == 6) {
            FILE *file = fopen("expenses.txt", "r");
            float total = 0;
            int found = 0;
            char searchCategory[30] = "";
            char reportMonth[3] = "";
            char reportYear[5] = "";

            if (choice == 5) {
                printf("Enter category to search: ");
                scanf("%29s", searchCategory);
                getchar();
            }

            if (choice == 6) {
                printf("Enter month (MM): ");
                scanf("%2s", reportMonth);
                printf("Enter year (YYYY): ");
                scanf("%4s", reportYear);
                getchar();
            }

            if (file == NULL) {
                printf("No expenses file found yet.\n");
                continue;
            }

            if (choice == 2) printf("\n========== ALL EXPENSES ==========\n");
            if (choice == 5) printf("\n========== SEARCH RESULTS ==========\n");
            if (choice == 6) printf("\n========== MONTHLY REPORT ==========\n");

            while (readExpense(file, &e)) {
                int match = 1;

                if (choice == 5 &&
                    strcmp(e.category, searchCategory) != 0)
                    match = 0;

                if (choice == 6 &&
    (strlen(e.date) < 10 ||
     strncmp(e.date + 3, reportMonth, 2) != 0 ||
     strncmp(e.date + 6, reportYear, 4) != 0))
{
    match = 0;
}

                if (choice == 2 || match) {
                    if (choice != 4) {
                        printf("\nAmount   : Rs. %.2f\n", e.amount);
                        printf("Category : %s\n", e.category);
                        printf("Date     : %s\n", e.date);
                        printf("Note     : %s\n", e.note);
                    }
                    total += e.amount;
                    found = 1;
                }
            }

            fclose(file);

            if (!found && choice != 4)
                printf("No matching expenses found.\n");

            if (choice == 4) {
                printf("Monthly budget : Rs. %.2f\n", budget);
                printf("Total recorded : Rs. %.2f\n", total);
                if (budget > total)
                    printf("Remaining      : Rs. %.2f\n", budget - total);
                else
                    printf("Over budget by : Rs. %.2f\n", total - budget);
            }

            if (choice == 6)
                printf("\nTotal for %s/%s: Rs. %.2f\n",
                       reportMonth, reportYear, total);
        }
        else if (choice == 3) {
            printf("Enter your monthly budget: ");
            if (scanf("%f", &budget) != 1 || budget < 0) {
                printf("Invalid budget!\n");
                budget = 0;
            } else {
                printf("Budget set to Rs. %.2f\n", budget);
            }
            getchar();
        }
        else if (choice == 7) {
            printf("Thank you for using FINGUARD!\n");
        }
        else {
            printf("Invalid choice. Enter 1 to 7.\n");
        }
    }

    return 0;
}