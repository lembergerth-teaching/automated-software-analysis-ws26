# gradestat

Build and run with the example data:

```bash
make
./a.out points.csv 4 bonus.txt
```

The Makefile calls `gcc gradestat.c` without `-o`, so the binary is `a.out`.

## Input

- `points.csv`: one submission per line, no header, format `id,name,exercise,points`.
  `id` must be in 0..199 (it indexes `total_points[200]`), `exercise` in 1..EXERCISES, points 0..25.
- `EXERCISES`: the number of exercises to report on (exercises 1..N). Use `4` to match `#define EXERCISES 4`.
- `bonus.txt` (optional): one student id per line; each line adds 5 bonus points.

Every exercise from 1 to N needs at least one line in `points.csv`, otherwise `report_average` divides by zero.
The histogram's last line (`100-109`) prints garbage because of the off-by-one read; that is one of the planted bugs.
