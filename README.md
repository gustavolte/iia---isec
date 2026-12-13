# TP2 IIA — Seleção de Projetos Incompatíveis

Implementação em C de algoritmos de pesquisa local, algoritmo genético e abordagens híbridas para o problema de maximização do benefício na seleção de projetos sujeitos a restrições de incompatibilidade.

## Compilação

```bash
gcc -O2 -Wall -Wextra -o tp2 tp2.c -lm
```

## Execução

Executar uma configuração específica sobre uma instância:

```bash
./tp2 instancia.txt [chave=valor ...]
```

Exemplos:

```bash
./tp2 projets_150.txt alg=sa viz=2 runs=10
./tp2 projets_150.txt alg=ga pop=200 ger=250 pm=0.01 rep=1
./tp2 projets_150.txt alg=h1 viz=2 pm=0.01
```

Executar todo o estudo experimental (T01 a T26) sobre as quatro instâncias:

```bash
./tp2 exp projets_10.txt projets_30.txt projets_70.txt projets_150.txt
```

Os resultados de cada execução são acrescentados ao ficheiro `resultados.csv` no diretório atual.

## Parâmetros suportados

- `alg`: `hc` (Trepa-Colinas), `sa` (Recristalização Simulada), `ga` (Algoritmo Genético), `h1` (Híbrido 1), `h2` (Híbrido 2)
- `viz`: `1` (inversão de 1 bit), `2` (troca 1 ↔ 0)
- `iguais`: `0` ou `1` (aceitação de soluções de qualidade igual na pesquisa local)
- `it`: número de iterações (`hc` / `sa`)
- `t0`, `tf`, `alfa`: temperatura inicial, temperatura mínima e fator de arrefecimento (`sa`)
- `pop`, `ger`: tamanho da população e número de gerações (`ga` / `h1` / `h2`)
- `sel`: `1` (torneio binário), `2` (roleta)
- `rec`: `1` (1 ponto), `2` (uniforme)
- `mut`: `1` (inversão de bit), `2` (troca)
- `pc`, `pm`: probabilidades de recombinação e mutação por gene
- `rep`: `0` (penalização), `1` (reparação)
- `runs`: número de execuções independentes (por omissão `10`)
