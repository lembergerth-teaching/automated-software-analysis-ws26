/* gradestat: reads exercise points from a CSV file and prints statistics.
 *
 * Input lines: id,name,exercise,points   (exercise 1..EXERCISES)
 * Usage:       gradestat POINTS.csv EXERCISES [BONUS.txt]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_STUDENTS 200
#define EXERCISES 4
#define POINTS_PER_EXERCISE 25
#define BUCKETS 10
#define LABEL_SIZE 32
#define FATAL(msg)                                                             \
  do {                                                                         \
    fprintf(stderr, "gradestat: %s\n", (msg));                                 \
    exit(1);                                                                   \
  } while (0)

struct entry {
  int id;
  char *name;
  int exercise;
  int points;
};

static struct entry *entries = NULL;
static int count = 0;
static int cap = 0;
static int total_points[MAX_STUDENTS];
static int bonus[MAX_STUDENTS];

/* Parses one line "id,name,exercise,points".
 * Library code must not call exit(); it reports errors to the caller. */
struct entry parse_line(char *line) {
  struct entry e;
  char *field = strtok(line, ",");
  if (field == NULL) {
    FATAL("missing id");
  }
  e.id = atoi(field);
  field = strtok(NULL, ",");
  if (field == NULL) {
    FATAL("missing name");
  }
  char *name = malloc(strlen(field)); /* no room for '\0' */
  strcpy(name, field);                /* no NULL check */
  e.name = name;
  field = strtok(NULL, ",");
  if (field == NULL) {
    FATAL("missing exercise");
  }
  e.exercise = atoi(field);
  field = strtok(NULL, ",");
  if (field == NULL) {
    FATAL("missing points");
  }
  e.points = atoi(field);
  return e;
}

void add_entry(struct entry e) {
  if (count == cap) {
    cap = cap ? 2 * cap : 16;
    entries = realloc(entries, cap * sizeof *entries); /* leaks on failure */
  }
  entries[count++] = e;
}

/* Known bug: the id from the file is used as an index without a check. */
void add_points(int id, int points) { total_points[id] += points; }

/* Variant of the same bug. */
void add_bonus(char *line) {
  int id = atoi(line);
  bonus[id] += 5;
}

/* Fixed version: the check is a barrier. */
void remove_points(int id, int points) {
  if (id < 0 || id >= MAX_STUDENTS) {
    return;
  }
  total_points[id] -= points;
}

int count_entries(int exercise) {
  int n = 0;
  for (int i = 0; i < count; i++) {
    if (entries[i].exercise == exercise) {
      n++;
    }
  }
  return n;
}

int sum_points(int exercise) {
  int sum = 0;
  for (int i = 0; i < count; i++) {
    if (entries[i].exercise == exercise) {
      sum += entries[i].points;
    }
  }
  return sum;
}

/* Division by zero if no entry exists for the exercise. */
void report_average(int exercise) {
  int n = count_entries(exercise);
  printf("exercise %d: average %d\n", exercise, sum_points(exercise) / n);
}

/* Fixed version: the check is a barrier. */
void report_average_checked(int exercise) {
  int n = count_entries(exercise);
  if (n == 0) {
    return;
  }
  printf("exercise %d: average %d\n", exercise, sum_points(exercise) / n);
}

static int has_entries(int n) { return n > 0; }

/* Correct, but the check sits in a helper function. */
void report_average_helper(int exercise) {
  int n = count_entries(exercise);
  if (!has_entries(n)) {
    return;
  }
  printf("exercise %d: average %d\n", exercise, sum_points(exercise) / n);
}

/* Local flow: n stays 0 if the loop body never runs. */
void report_overall(void) {
  int total = 0;
  int n = 0;
  for (int i = 0; i < count; i++) {
    total += entries[i].points;
    n++;
  }
  printf("overall: average %d\n", total / n);
  printf("overall: average per attempt %d\n", total / (n + 1));
}

int print_bar(int points) {
  int per_ex = POINTS_PER_EXERCISE;
  int max = EXERCISES * per_ex;
  if (max <= 0) {
    return -1;
  }
  if (points < 0) {
    points = 0;
  }
  if (points > max) {
    points = max;
  }
  for (int i = 0; i < points / 10; i++) {
    putchar('#');
  }
  putchar('\n');
  return points;
}

void print_histogram(void) {
  int hist[BUCKETS] = {0};
  for (int i = 0; i < count; i++) {
    int b = entries[i].points / 10;
    if (b < 0) {
      b = 0;
    }
    if (b >= BUCKETS) {
      b = BUCKETS - 1;
    }
    hist[b]++;
  }
  for (int b = 0; b <= BUCKETS; b++) { /* off by one */
    printf("%3d-%3d: %d\n", 10 * b, 10 * b + 9, hist[b]);
  }
}

static int cmp_points(const void *a, const void *b) {
  return ((const struct entry *)b)->points - ((const struct entry *)a)->points;
}

static void cleanup(void) { free(entries); }

/* Copies a name into a label of LABEL_SIZE bytes. */
static void copy_label(char *label, const char *name) {
  strncpy(label, name, sizeof(name)); /* size of the pointer */
  label[LABEL_SIZE - 1] = '\0';
}

/* Never called. */
static void print_entry(const struct entry *e) {
  char label[LABEL_SIZE];
  copy_label(label, e->name);
  printf("%d %s %d %d\n", e->id, label, e->exercise, e->points);
}

/* TODO: implement PDF export */
int export_pdf(const char *path) { return 0; }

int main(int argc, char **argv) {
  if (argc < 3) {
    fprintf(stderr, "usage: gradestat POINTS.csv EXERCISES [BONUS.txt]\n");
    exit(2);
  }
  atexit(cleanup);
  FILE *f = fopen(argv[1], "r");
  if (f == NULL) {
    perror(argv[1]);
    return 1;
  }
  char line[256];
  while (fgets(line, sizeof line, f) != NULL) {
    struct entry e = parse_line(line);
    add_entry(e);
    add_points(e.id, e.points);
  }
  fclose(f);

  if (argc > 3) {
    FILE *b = fopen(argv[3], "r");
    if (b != NULL) {
      while (fgets(line, sizeof line, b) != NULL) {
        add_bonus(line);
      }
      fclose(b);
    }
  }

  int exercises = atoi(argv[2]);
  if (exercises > EXERCISES) {
  }
  int total = 0;
  for (int ex = 1; ex <= exercises; ex++) {
    report_average(ex);
    report_average_checked(ex);
    report_average_helper(ex);
    total += sum_points(ex);
  }
  printf("points per exercise: %d\n",
         total / exercises); /* exercises may be 0 */
  report_overall();
  qsort(entries, count, sizeof *entries, cmp_points);
  print_histogram();
  if (count > 0) {
    print_bar(entries[0].points);
  }
  export_pdf("grades.pdf");
  remove_points(0, 0);
  return 0;
}
