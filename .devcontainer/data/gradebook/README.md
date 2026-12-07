# gradebook

Example program for exercise sheet 8 (CodeQL). Build and run with the example data:

```bash
make
./a.out students.txt points.csv withdrawn.txt
./a.out students.txt points.csv withdrawn.txt 2410006
```

## Input

- `students.txt`: first line the number of students (1..500), then one line `matnr,name` per student.
- `points.csv`: first line the number of exercises, then one line `matnr,exercise,points` per submission.
- `withdrawn.txt`: one matriculation number per line.
- Optional fourth argument: print only the line of this student.

