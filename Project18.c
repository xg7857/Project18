#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAXN 200
typedef struct { long id; char name[32]; int kor, eng, math; } Student;
typedef long (*HashFn)(long key, int m);

static Student data[MAXN];
static int n = 0;

long h_div(long key, int m) { return key % m; }

long h_mid(long key, int m) {
    unsigned long long sq = (unsigned long long)key * key;
    long mid = (long)((sq / 10000ULL) % 10000ULL);
    return mid % m;
}

long h_fold(long key, int m) {
    long sum = 0;
    while (key > 0) { sum += key % 1000; key /= 1000; }
    return sum % m;
}

typedef struct {
    int m, s, cap;
    int *used;
    int *idx;
    HashFn fn;
} Table;

void table_init(Table *t, int m, int s, HashFn fn) {
    t->m = m; t->s = s; t->cap = m * s; t->fn = fn;
    t->used = calloc(t->cap, sizeof(int));
    t->idx = calloc(t->cap, sizeof(int));
}
void table_free(Table *t) { free(t->used); free(t->idx); }

void table_insert(Table *t, int si, int *collisions, int *probe) {
    long b = t->fn(data[si].id, t->m);
    int pos = (int)(b * t->s), cnt = 0, col = 0;
    for (;;) {
        cnt++;
        if (!t->used[pos]) { t->used[pos] = 1; t->idx[pos] = si; break; }
        col++;
        pos = (pos + 1) % t->cap;
    }
    *collisions = col; *probe = cnt;
}

int table_search(const Table *t, long id) {
    int pos = (int)(t->fn(id, t->m) * t->s);
    for (int c = 0; c < t->cap; c++) {
        if (!t->used[pos]) return -1;
        if (data[t->idx[pos]].id == id) return t->idx[pos];
        pos = (pos + 1) % t->cap;
    }
    return -1;
}

typedef struct { int collisions, maxprobe; } Result;

Result build(Table *t, int m, int s, HashFn fn) {
    Result r = {0, 0};
    table_init(t, m, s, fn);
    for (int i = 0; i < n; i++) {
        int c, p;
        table_insert(t, i, &c, &p);
        r.collisions += c;
        if (p > r.maxprobe) r.maxprobe = p;
    }
    return r;
}

void print_distribution(const char *name, HashFn fn, int m) {
    int *cnt = calloc(m, sizeof(int));
    for (int i = 0; i < n; i++) cnt[fn(data[i].id, m)]++;
    int hist[16] = {0}, maxc = 0, empty = 0;
    for (int b = 0; b < m; b++) {
        if (cnt[b] > maxc) maxc = cnt[b];
        if (cnt[b] == 0) empty++;
        hist[cnt[b] < 15 ? cnt[b] : 15]++;
    }
    printf("  [%s] 빈 버킷 %d개, 버킷당 최대 키 수 %d\n    키 수별 버킷 수: ", name, empty, maxc);
    for (int k = 0; k <= maxc; k++) printf("%d개=%d버킷%s", k, hist[k], k < maxc ? ", " : "\n");
    printf("    버킷별 키 수(0~%d번):\n    ", m - 1);
    for (int b = 0; b < m; b++) {
        printf("%d", cnt[b]);
        if (b % 50 == 49) printf("\n    "); else if (b % 10 == 9) printf(" ");
    }
    printf("\n");
    free(cnt);
}

int cmp_student(const void *a, const void *b) {
    long x = ((const Student *)a)->id, y = ((const Student *)b)->id;
    return (x > y) - (x < y);
}

int bsearch_id(const Student *arr, int cnt, long id) {
    int lo = 0, hi = cnt - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (arr[mid].id == id) return mid;
        if (arr[mid].id < id) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

static double now_ns(void) {
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1e9 + ts.tv_nsec;
}

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : "dataset_id_ascending_100_sampled_.csv";
    FILE *fp = fopen(path, "r");
    if (!fp) { perror("fopen"); return 1; }
    char line[256];
    fgets(line, sizeof line, fp);
    while (fgets(line, sizeof line, fp) && n < MAXN) {
        char g[8];
        Student *s = &data[n];
        if (sscanf(line, "%ld,%31[^,],%7[^,],%d,%d,%d", &s->id, s->name, g, &s->kor, &s->eng, &s->math) == 6) n++;
    }
    fclose(fp);
    printf("읽은 학생 수: %d명\n\n", n);

    printf("[Experiment 1] Prime vs Non-Prime (해시 함수: 제산법)\n\n");
    printf("m     s     Capacity     Collisions\n-----------------------------------\n");
    int ms[][2] = {{101, 2}, {100, 2}};
    for (int i = 0; i < 2; i++) {
        Table t; Result r = build(&t, ms[i][0], ms[i][1], h_div);
        printf("%-5d %-5d %-12d %d\n", ms[i][0], ms[i][1], t.cap, r.collisions);
        table_free(&t);
    }
    printf("\n(추가 비교: 용량이 비슷한 다른 구성)\n");
    printf("m     s     Capacity     Collisions   Prime?\n-------------------------------------------\n");
    int extra[][2] = {{53, 4}, {52, 4}, {211, 1}, {210, 1}, {128, 2}, {127, 2}};
    for (int i = 0; i < 6; i++) {
        int m = extra[i][0], p = 1;
        for (int d = 2; d * d <= m; d++) if (m % d == 0) p = 0;
        Table t; Result r = build(&t, m, extra[i][1], h_div);
        printf("%-5d %-5d %-12d %-12d %s\n", m, extra[i][1], t.cap, r.collisions, p ? "소수" : "합성수");
        table_free(&t);
    }

    int m2 = 101, s2 = 2;
    printf("\n[Experiment 2] Hash Functions (m=%d, s=%d, Capacity=%d)\n\n", m2, s2, m2 * s2);
    const char *names[] = {"Division", "Mid-Square", "Folding"};
    HashFn fns[] = {h_div, h_mid, h_fold};
    printf("Method       Collisions    Max Probe Length\n--------------------------------------------\n");
    for (int i = 0; i < 3; i++) {
        Table t; Result r = build(&t, m2, s2, fns[i]);
        printf("%-12s %-13d %d\n", names[i], r.collisions, r.maxprobe);
        table_free(&t);
    }
    printf("\nBucket key distribution (해시 결과 기준 버킷별 키 개수)\n");
    for (int i = 0; i < 3; i++) print_distribution(names[i], fns[i], m2);

    srand(18);
    int target = rand() % n;
    long tid = data[target].id;
    const long K = 5000000;
    Table ht; build(&ht, m2, s2, h_div);
    Student *sorted = malloc(n * sizeof(Student));
    memcpy(sorted, data, n * sizeof(Student));
    qsort(sorted, n, sizeof(Student), cmp_student);

    volatile long sink = 0;
    double t0 = now_ns();
    for (long k = 0; k < K; k++) { int r = table_search(&ht, tid); sink += r; }
    double hash_ns = now_ns() - t0;
    t0 = now_ns();
    for (long k = 0; k < K; k++) { int r = bsearch_id(sorted, n, tid); sink += r; }
    double bin_ns = now_ns() - t0;

    int hi = table_search(&ht, tid), bi = bsearch_id(sorted, n, tid);
    printf("\n[Experiment 3] Search Performance\n\n");
    printf("검색 학번: %ld\n", tid);
    printf("  Hash   결과: %s, 국어 %d, 영어 %d, 수학 %d, 총점 %d\n", data[hi].name, data[hi].kor, data[hi].eng, data[hi].math, data[hi].kor + data[hi].eng + data[hi].math);
    printf("  Binary 결과: %s, 국어 %d, 영어 %d, 수학 %d, 총점 %d\n\n", sorted[bi].name, sorted[bi].kor, sorted[bi].eng, sorted[bi].math, sorted[bi].kor + sorted[bi].eng + sorted[bi].math);
    printf("Searches : %ld\n\n", K);
    printf("Method           Total Time(ms)   Average Time(ns)\n------------------------------------------------\n");
    printf("Hash Search      %-16.3f %.2f\n", hash_ns / 1e6, hash_ns / K);
    printf("Binary Search    %-16.3f %.2f\n", bin_ns / 1e6, bin_ns / K);
    free(sorted); table_free(&ht);
    return 0;
}
