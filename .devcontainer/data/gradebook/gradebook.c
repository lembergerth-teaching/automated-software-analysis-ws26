/* gradebook: collects the exercise points of the registered students of a
 * course and prints one report line per student.
 *
 * STUDENTS   first line: number of students; then "matnr,name" per line
 * POINTS     first line: number of exercises; then "matnr,exercise,points"
 * WITHDRAWN  one matriculation number per line
 * Usage:     gradebook STUDENTS POINTS WITHDRAWN [MATNR]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 500
#define NAME_SIZE 64
#define COLUMN 20
#define POINTS_PER_EXERCISE 25

struct student {
  int matnr;
  char name[NAME_SIZE];
  int *points; /* one entry per exercise */
  int withdrawn;
};

static struct student *book = NULL;
static int capacity = 0;
static int count = 0;

void log_error(const char *msg) { fprintf(stderr, "gradebook: %s\n", msg); }

/* Reads the first line of an input file, which holds a single number. */
int read_count(FILE *f) {
  char line[32];
  if (fgets(line, sizeof line, f) == NULL) {
    return 0;
  }
  return atoi(line);
}

struct student *new_book(int students) {
  return malloc(students * sizeof(struct student));
}

int *new_points(int exercises) {
  int *p = malloc(exercises * sizeof(int));
  if (p == NULL) {
    log_error("out of memory");
    exit(1);
  }
  for (int i = 0; i < exercises; i++) {
    p[i] = 0;
  }
  return p;
}

/* Returns the slot of a matriculation number, or -1 if it is not registered. */
int find_slot(int matnr) {
  for (int i = 0; i < count; i++) {
    if (book[i].matnr == matnr) {
      return i;
    }
  }
  return -1;
}

void register_student(int matnr, const char *name, int exercises) {
  if (count == capacity) {
    log_error("more students than announced in the first line");
    return;
  }
  if (find_slot(matnr) != -1) {
    char msg[128];
    snprintf(msg, sizeof msg, "%s is registered twice", name);
    log_error(msg);
    return;
  }
  struct student *s = &book[count++];
  s->matnr = matnr;
  snprintf(s->name, sizeof s->name, "%s", name);
  s->points = new_points(exercises);
  s->withdrawn = 0;
}

void record_points(int matnr, int exercise, int points) {
  int slot = find_slot(matnr);
  book[slot].points[exercise - 1] = points;
}

void withdraw(int matnr) {
  int slot = find_slot(matnr);
  if (slot < 0) {
    log_error("withdrawal of an unregistered student");
    return;
  }
  book[slot].withdrawn = 1;
}

int total_points(const struct student *s, int exercises) {
  int total = 0;
  for (int e = 1; e <= exercises; e++) {
    total += s->points[e - 1];
  }
  return total;
}

/* Returns the name for the report column. Names that do not fit are
 * shortened to the first name and the initial of the last name. */
const char *column_name(const char *name) {
  char shortened[COLUMN + 1];
  const char *result = name;
  const char *last = strrchr(name, ' ');
  if (strlen(name) > COLUMN && last != NULL) {
    int first = (int)strcspn(name, " ");
    snprintf(shortened, sizeof shortened, "%.*s %c.", first, name, last[1]);
    result = shortened;
  }
  return result;
}

/* Returns a percentage as text, e.g. "87.5%". */
const char *percent_text(double percent) {
  static char text[8];
  snprintf(text, sizeof text, "%.1f%%", percent);
  return text;
}

/* Returns the German grade for a percentage. */
const char *grade(int percent) {
  static const int limits[] = {95, 90, 85, 80, 75, 70, 65, 60, 55, 50};
  static const char *grades[] = {"1.0", "1.3", "1.7", "2.0", "2.3",
                                 "2.7", "3.0", "3.3", "3.7", "4.0"};
  for (int i = 0; i < 10; i++) {
    if (percent >= limits[i]) {
      return grades[i];
    }
  }
  return "5.0";
}

void print_line(const struct student *s, int exercises) {
  int max = exercises * POINTS_PER_EXERCISE;
  int total = total_points(s, exercises);
  double average = total / exercises;
  double percent = 100.0 * total / max;
  printf("%7d  %-*s  %4d  %5.1f  %6s  %s\n", s->matnr, COLUMN,
         column_name(s->name), total, average, percent_text(percent),
         grade((int)percent));
}

void print_student(int matnr, int exercises) {
  int slot = find_slot(matnr);
  if (slot == -1) {
    printf("%d is not registered\n", matnr);
    return;
  }
  print_line(&book[slot], exercises);
}

void read_students(FILE *f, int exercises) {
  char line[128];
  while (fgets(line, sizeof line, f) != NULL) {
    line[strcspn(line, "\n")] = '\0';
    char *comma = strchr(line, ',');
    if (comma == NULL) {
      log_error("malformed line in the student list");
      continue;
    }
    *comma = '\0';
    register_student(atoi(line), comma + 1, exercises);
  }
}

void read_points(FILE *f, int exercises) {
  char line[128];
  while (fgets(line, sizeof line, f) != NULL) {
    int matnr, exercise, points;
    if (sscanf(line, "%d,%d,%d", &matnr, &exercise, &points) != 3) {
      log_error("malformed line in the points file");
      continue;
    }
    if (exercise < 1 || exercise > exercises) {
      log_error("exercise number out of range");
      continue;
    }
    record_points(matnr, exercise, points);
  }
}

void read_withdrawals(FILE *f) {
  char line[32];
  while (fgets(line, sizeof line, f) != NULL) {
    withdraw(atoi(line));
  }
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: gradebook STUDENTS POINTS WITHDRAWN [MATNR]\n");
    return 2;
  }
  FILE *sf = fopen(argv[1], "r");
  FILE *pf = fopen(argv[2], "r");
  FILE *wf = fopen(argv[3], "r");
  if (sf == NULL || pf == NULL || wf == NULL) {
    log_error("cannot open the input files");
    return 1;
  }

  int students = read_count(sf);
  if (students <= 0 || students > MAX_STUDENTS) {
    log_error("invalid number of students");
    return 1;
  }
  book = new_book(students);
  if (book == NULL) {
    log_error("out of memory");
    return 1;
  }
  capacity = students;

  int exercises = read_count(pf);
  read_students(sf, exercises);
  read_points(pf, exercises);
  read_withdrawals(wf);
  fclose(sf);
  fclose(pf);
  fclose(wf);

  if (argc > 4) {
    print_student(atoi(argv[4]), exercises);
    return 0;
  }
  for (int i = 0; i < count; i++) {
    if (!book[i].withdrawn) {
      print_line(&book[i], exercises);
    }
  }
  return 0;
}
