#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAXN 500
#define MAXM 2000
#define MAXPOP 500

typedef struct { int x[MAXN]; double fit; } Sol;

typedef struct {
    char alg[8];
    int it, viz, iguais;
    double t0, tf, alfa;
    int pop, ger, sel, rec, mut;
    double pc, pm;
    int rep;
    int runs;
} Par;

static int N, M, V[MAXN], A[MAXM], B[MAXM], maxV;
static int melhor;
static long geradas, invalidas;

static double frand(void) { return rand() / (RAND_MAX + 1.0); }
static int irand(int n) { return rand() % n; }

static void ler(const char *nome) {
    FILE *f = fopen(nome, "r");
    if (!f || fscanf(f, "%d %d", &N, &M) != 2 || N < 2 || N > MAXN || M < 0 || M > MAXM) {
        fprintf(stderr, "Erro no ficheiro %s\n", nome); exit(1);
    }
    maxV = 0;
    for (int i = 0; i < N; i++) {
        if (fscanf(f, "%d", &V[i]) != 1) exit(1);
        if (V[i] > maxV) maxV = V[i];
    }
    for (int k = 0; k < M; k++) {
        if (fscanf(f, "%d %d", &A[k], &B[k]) != 2) exit(1);
        A[k]--; B[k]--;
    }
    fclose(f);
}

static void reparar(int *x) {
    for (int k = 0; k < M; k++)
        if (x[A[k]] && x[B[k]])
            x[V[A[k]] < V[B[k]] ? A[k] : B[k]] = 0;
    int ini = irand(N);
    for (int d = 0; d < N; d++) {
        int i = (ini + d) % N, livre = 1;
        if (x[i]) continue;
        for (int k = 0; k < M && livre; k++)
            if ((A[k] == i && x[B[k]]) || (B[k] == i && x[A[k]])) livre = 0;
        if (livre) x[i] = 1;
    }
}

static void avaliar(Sol *s, const Par *p) {
    int soma = 0, viol = 0;
    for (int k = 0; k < M; k++) viol += s->x[A[k]] && s->x[B[k]];
    geradas++;
    if (viol) {
        invalidas++;
        if (p->rep) { reparar(s->x); viol = 0; }
    }
    for (int i = 0; i < N; i++) soma += s->x[i] * V[i];
    s->fit = soma - (double)viol * (maxV + 1);
    if (!viol && soma > melhor) melhor = soma;
}

static void aleatoria(Sol *s, const Par *p) {
    for (int i = 0; i < N; i++) s->x[i] = irand(2);
    avaliar(s, p);
}

static void vizinho(const Sol *s, Sol *v, int viz) {
    *v = *s;
    int i = irand(N);
    if (viz == 1) { v->x[i] ^= 1; return; }
    int j = irand(N);
    for (int t = 0; t < 4 * N && v->x[j] == v->x[i]; t++) j = irand(N);
    if (v->x[i] == v->x[j]) { v->x[i] ^= 1; return; }
    int aux = v->x[i]; v->x[i] = v->x[j]; v->x[j] = aux;
}

static void local(Sol *s, const Par *p, int it, int sa) {
    Sol v;
    double T = p->t0;
    for (int k = 0; k < it; k++) {
        vizinho(s, &v, p->viz);
        avaliar(&v, p);
        double d = v.fit - s->fit;
        if (d > 0 || (d == 0 && p->iguais) || (sa && d < 0 && frand() < exp(d / T)))
            *s = v;
        if (sa) { T *= p->alfa; if (T < p->tf) T = p->tf; }
    }
}

static int selecionar(const Sol *P, const Par *p) {
    if (p->sel == 1) {
        int a = irand(p->pop), b = irand(p->pop);
        return P[a].fit > P[b].fit ? a : b;
    }
    double min = P[0].fit, total = 0;
    for (int i = 1; i < p->pop; i++) if (P[i].fit < min) min = P[i].fit;
    for (int i = 0; i < p->pop; i++) total += P[i].fit - min + 1;
    double r = frand() * total;
    for (int i = 0; i < p->pop; i++) {
        r -= P[i].fit - min + 1;
        if (r <= 0) return i;
    }
    return p->pop - 1;
}

static void recombinar(Sol *f, const Sol *m, const Par *p) {
    int corte = 1 + irand(N - 1);
    for (int i = 0; i < N; i++)
        if (p->rec == 1 ? i >= corte : irand(2)) f->x[i] = m->x[i];
}

static void mutar(Sol *s, const Par *p) {
    for (int i = 0; i < N; i++) {
        if (frand() >= p->pm) continue;
        if (p->mut == 1) s->x[i] ^= 1;
        else { int j = irand(N), aux = s->x[i]; s->x[i] = s->x[j]; s->x[j] = aux; }
    }
}

static void genetico(const Par *p, int hib) {
    static Sol P[MAXPOP], F[MAXPOP];
    for (int i = 0; i < p->pop; i++) {
        aleatoria(&P[i], p);
        if (hib == 1) local(&P[i], p, 200, 0);
    }
    for (int g = 0; g < p->ger; g++) {
        int b = 0;
        for (int i = 1; i < p->pop; i++) if (P[i].fit > P[b].fit) b = i;
        if (hib == 2 && g % 10 == 0) local(&P[b], p, 200, 0);
        F[0] = P[b];
        for (int i = 1; i < p->pop; i++) {
            F[i] = P[selecionar(P, p)];
            if (frand() < p->pc) recombinar(&F[i], &P[selecionar(P, p)], p);
            mutar(&F[i], p);
            avaliar(&F[i], p);
        }
        memcpy(P, F, p->pop * sizeof(Sol));
    }
}

static void correr(const char *inst, const Par *p, FILE *csv, const char *teste) {
    double soma = 0, soma2 = 0, pinv = 0;
    int top = 0;
    for (int r = 1; r <= p->runs; r++) {
        srand(1000 + r * 7919);
        melhor = 0; geradas = invalidas = 0;
        if (!strcmp(p->alg, "hc") || !strcmp(p->alg, "sa")) {
            Sol s;
            aleatoria(&s, p);
            local(&s, p, p->it, p->alg[0] == 's');
        } else
            genetico(p, !strcmp(p->alg, "h1") ? 1 : !strcmp(p->alg, "h2") ? 2 : 0);
        double inv = 100.0 * invalidas / geradas;
        fprintf(csv, "%s;%s;%s;%d;%d;%d;%g;%g;%g;%d;%d;%d;%d;%d;%g;%g;%d;%d;%d;%.2f\n",
                teste, inst, p->alg, p->it, p->viz, p->iguais, p->t0, p->tf, p->alfa,
                p->pop, p->ger, p->sel, p->rec, p->mut, p->pc, p->pm, p->rep, r, melhor, inv);
        soma += melhor; soma2 += (double)melhor * melhor; pinv += inv;
        if (melhor > top) top = melhor;
    }
    double media = soma / p->runs;
    double var = p->runs > 1 ? (soma2 - p->runs * media * media) / (p->runs - 1) : 0;
    printf("%-10s %-20s %-3s melhor=%d media=%.1f desvio=%.1f invalidas=%.1f%%\n",
           teste, inst, p->alg, top, media, sqrt(var > 0 ? var : 0), pinv / p->runs);
}

static Par base(void) {
    Par p = {"hc", 50000, 1, 1, 100, 0.1, 0.999, 100, 500, 1, 2, 1, 0.8, 0.002, 1, 10};
    return p;
}

static void definir(Par *p, const char *arg) {
    char c[16], v[16];
    if (sscanf(arg, "%15[^=]=%15s", c, v) != 2) { fprintf(stderr, "Argumento: %s\n", arg); exit(1); }
    if (!strcmp(c, "alg")) snprintf(p->alg, sizeof p->alg, "%.7s", v);
    else if (!strcmp(c, "it")) p->it = atoi(v);
    else if (!strcmp(c, "viz")) p->viz = atoi(v);
    else if (!strcmp(c, "iguais")) p->iguais = atoi(v);
    else if (!strcmp(c, "t0")) p->t0 = atof(v);
    else if (!strcmp(c, "tf")) p->tf = atof(v);
    else if (!strcmp(c, "alfa")) p->alfa = atof(v);
    else if (!strcmp(c, "pop")) p->pop = atoi(v);
    else if (!strcmp(c, "ger")) p->ger = atoi(v);
    else if (!strcmp(c, "sel")) p->sel = atoi(v);
    else if (!strcmp(c, "rec")) p->rec = atoi(v);
    else if (!strcmp(c, "mut")) p->mut = atoi(v);
    else if (!strcmp(c, "pc")) p->pc = atof(v);
    else if (!strcmp(c, "pm")) p->pm = atof(v);
    else if (!strcmp(c, "rep")) p->rep = atoi(v);
    else if (!strcmp(c, "runs")) p->runs = atoi(v);
    else { fprintf(stderr, "Parametro desconhecido: %s\n", c); exit(1); }
    if (p->pop < 2 || p->pop > MAXPOP || p->runs < 1) { fprintf(stderr, "pop ou runs invalido\n"); exit(1); }
}

static const char *TESTES[] = {
    "alg=hc", "alg=hc it=500", "alg=hc it=2000", "alg=hc viz=2 iguais=0", "alg=hc viz=2", "alg=hc rep=0",
    "alg=sa", "alg=sa viz=2", "alg=sa t0=10", "alg=sa t0=1000", "alg=sa tf=1", "alg=sa alfa=0.99", "alg=sa alfa=0.9999",
    "alg=ga", "alg=ga pop=50 ger=1000", "alg=ga pop=200 ger=250", "alg=ga pc=0.5", "alg=ga pc=1",
    "alg=ga pm=0.001", "alg=ga pm=0.01", "alg=ga sel=2", "alg=ga rec=1", "alg=ga mut=2", "alg=ga rep=0",
    "alg=h1 viz=2 pm=0.01", "alg=h2 viz=2 pm=0.01"
};

int main(int argc, char **argv) {
    if (argc < 2) { printf("Uso: tp2 inst.txt [chave=valor] | tp2 exp inst...\n"); return 1; }
    int exp_ = !strcmp(argv[1], "exp");
    FILE *csv = fopen("resultados.csv", "a");
    if (!csv) return 1;
    fseek(csv, 0, SEEK_END);
    if (ftell(csv) == 0)
        fprintf(csv, "teste;instancia;alg;it;viz;iguais;t0;tf;alfa;pop;ger;sel;rec;mut;pc;pm;rep;execucao;melhor;pct_invalidas\n");
    if (exp_) {
        for (int i = 2; i < argc; i++) {
            ler(argv[i]);
            for (size_t t = 0; t < sizeof TESTES / sizeof *TESTES; t++) {
                Par p = base();
                char linha[64], nome[16];
                strcpy(linha, TESTES[t]);
                for (char *a = strtok(linha, " "); a; a = strtok(NULL, " ")) definir(&p, a);
                snprintf(nome, sizeof nome, "T%02d", (int)t + 1);
                correr(argv[i], &p, csv, nome);
                fflush(csv); fflush(stdout);
            }
        }
    } else {
        Par p = base();
        for (int i = 2; i < argc; i++) definir(&p, argv[i]);
        ler(argv[1]);
        correr(argv[1], &p, csv, "manual");
    }
    fclose(csv);
    return 0;
}
