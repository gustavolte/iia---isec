# Relatório — Trabalho Prático n.º 2

---

**Unidade Curricular:** Introdução à Inteligência Artificial (IIA)  
**Curso:** Licenciatura em Engenharia Informática  
**Ano Letivo:** 2026/2027 — 2.º Ano, 1.º Semestre  
**Título:** Problema de Otimização — Seleção de Projetos Incompatíveis  

**Grupo de Trabalho:**
- **Aluno 1:** [Nome Completo] — [N.º de Estudante]
- **Aluno 2:** [Nome Completo] — [N.º de Estudante]

**Data:** Dezembro de 2026

---

## 1. Introdução

O problema da **Seleção de Projetos Incompatíveis** consiste em escolher, a partir de um conjunto de $N$ projetos candidatos com benefícios individuais conhecidos $V_1, V_2, \dots, V_N$, o subconjunto que maximiza o benefício total acumulado, respeitando $M$ restrições de incompatibilidade entre pares de projetos. Formalmente, trata-se de uma formulação equivalente ao *Maximum Weight Independent Set* (MWIS) num grafo não orientado, em que cada vértice representa um projeto com peso $V_i$ e cada aresta $(i, j)$ representa uma incompatibilidade que impede a seleção simultânea dos dois projetos.

Trata-se de um problema de otimização combinatória NP-difícil: o espaço de estados tem dimensão $2^N$, tornando a procura exaustiva impraticável à medida que $N$ cresce (como nas instâncias de 30, 70 e 150 projetos). Torna-se assim necessário recorrer a meta-heurísticas capazes de encontrar soluções válidas de elevada qualidade em tempo reduzido.

O presente trabalho tem como objetivos:
1. Formular o problema sobre uma representação binária de $N$ posições e implementar duas estratégias de tratamento de restrições (penalização e reparação).
2. Implementar e comparar algoritmos de pesquisa local (**Trepa-Colinas *First-Choice*** e **Recristalização Simulada**), um **Algoritmo Genético** com diferentes operadores de seleção, recombinação e mutação, e **duas abordagens híbridas**.
3. Realizar um estudo experimental sistemático sobre quatro instâncias de dimensões e densidades distintas ($N \in \{10, 30, 70, 150\}$), analisando a qualidade média, taxa de sucesso, distância ao ótimo, percentagem de soluções inválidas geradas e custo computacional.

---

## 2. Formulação do Problema

### 2.1 Representação

Cada solução candidata é representada obrigatoriamente por um vetor binário $x = (x_1, x_2, \dots, x_N) \in \{0, 1\}^N$ (implementado em C na estrutura `Sol` com tamanho máximo `MAXN = 500`), onde:
- $x_i = 1$ indica que o projeto $i$ foi selecionado;
- $x_i = 0$ indica que o projeto $i$ não foi selecionado.

### 2.2 Função de Avaliação e Deteção de Incompatibilidades

Para uma dada solução $x$, o programa percorre a lista dos $M$ pares incompatíveis $(A_k, B_k)$ (lidos do ficheiro de entrada com conversão de índices de $1\dots N$ para $0\dots N-1$) e contabiliza o número de violações:

$$\text{viol}(x) = \sum_{k=0}^{M-1} (x_{A_k} \cdot x_{B_k})$$

O benefício bruto corresponde à soma dos benefícios dos projetos ativos:

$$\text{soma}(x) = \sum_{i=0}^{N-1} x_i \cdot V_i$$

Uma solução é válida se e só se $\text{viol}(x) = 0$. Sempre que uma solução é avaliada na função `avaliar`, incrementa-se o contador `geradas`; se $\text{viol}(x) > 0$, incrementa-se também `invalidas`, permitindo medir com exatidão a percentagem de soluções inválidas produzidas durante a pesquisa. O melhor benefício válido da execução (`melhor`) é atualizado apenas quando $\text{viol}(x) = 0$.

### 2.3 Tratamento de Soluções Inválidas: Penalização vs. Reparação

Foram implementadas e comparadas duas estratégias através do parâmetro `rep`:

1. **Penalização (`rep = 0`):** A solução mantém os seus conflitos intactos e recebe uma penalização proporcional ao número de pares violados:
   $$\text{fit}(x) = \text{soma}(x) - \text{viol}(x) \cdot (\max_i V_i + 1)$$
   A constante de penalização $\max_i V_i + 1$ garante que qualquer violação de incompatibilidade custa mais do que o benefício do projeto mais valioso da instância. Deste modo, remover um dos projetos em conflito produz sempre um aumento líquido de aptidão, guiando a pesquisa para a região admissível sem impedir a travessia temporária por soluções inválidas.

2. **Reparação (`rep = 1`):** Quando $\text{viol}(x) > 0$, a função `reparar` transforma $x$ numa solução válida maximal em duas fases:
   - **Fase de remoção:** percorre os $M$ pares incompatíveis e, para cada par $(A_k, B_k)$ selecionado em simultâneo, desativa o projeto com menor benefício individual ($V_{A_k} < V_{B_k}$).
   - **Fase de preenchimento guloso aleatório:** a partir de um índice inicial aleatório `ini = irand(N)`, percorre ciclicamente todos os $N$ projetos e ativa qualquer projeto $i$ atualmente a $0$ que não tenha conflito com nenhum projeto já selecionado.

   Este mecanismo garante duas propriedades importantes: todas as soluções avaliadas passam a ser válidas após reparação ($\text{fit}(x) = \text{soma}(x)$), e nenhuma solução reparada fica "sub-ocupada", sendo sempre um conjunto independente maximal.

---

## 3. Algoritmos Implementados

### 3.1 Estruturas de Vizinhança (Pesquisa Local)

Para a pesquisa local e para a componente local dos algoritmos híbridos, foram definidas duas estruturas de vizinhança na função `vizinho`:

- **Vizinhança 1 (`viz = 1`, inversão de um bit):** seleciona aleatoriamente uma posição $i \in \{0, \dots, N-1\}$ e inverte o seu valor ($x_i \leftarrow x_i \oplus 1$). É um movimento elementar que altera em $\pm 1$ o número de projetos selecionados.
- **Vizinhança 2 (`viz = 2`, troca $1 \leftrightarrow 0$):** seleciona uma posição aleatória $i$ e procura uma posição $j$ com estado oposto ($x_j \neq x_i$, tentando até $4N$ sorteios; caso não encontre, recorre à inversão de $x_i$), trocando os seus valores. Na prática, desativa um projeto selecionado e ativa simultaneamente um projeto não selecionado.

### 3.2 Pesquisa Local

- **Trepa-Colinas *First-Choice* (`alg = hc`):** parte de uma solução inicial aleatória (`aleatoria`) e, durante `it` iterações, gera um vizinho aleatório `v` de cada vez. Aceita `v` imediatamente sempre que a sua qualidade melhora ($d = \text{fit}(v) - \text{fit}(s) > 0$) ou, se `iguais = 1`, quando a qualidade é igual ($d = 0$).
- **Recristalização Simulada (`alg = sa`):** segue a mesma geração estocástica de vizinhos, mas permite aceitar soluções piores ($d < 0$) com probabilidade de Boltzmann $p = \exp(d / T)$. A temperatura inicial `t0` é reduzida geometricamente a cada iteração segundo $T \leftarrow \max(T \cdot \alpha, t_f)$, permitindo exploração ampla no início e convergência gradual à medida que $T$ se aproxima de `tf`.

### 3.3 Algoritmo Genético (`alg = ga`)

O Algoritmo Genético evolui uma população de `pop` indivíduos ao longo de `ger` gerações, preservando o melhor indivíduo de cada geração por **elitismo** (`F[0] = P[b]`):

- **Métodos de Seleção (`selecionar`):**
  - **Torneio binário (`sel = 1`):** sorteia dois indivíduos da população e seleciona o de maior aptidão. Mantém pressão seletiva constante e independente da escala absoluta de $\text{fit}$.
  - **Roleta (`sel = 2`):** atribui probabilidade proporcional à aptidão transladada $\text{fit}_i - \min_j \text{fit}_j + 1$, evitando valores negativos em caso de penalização.
- **Operadores de Recombinação (`recombinar`, aplicados com probabilidade `pc`):**
  - **1 ponto (`rec = 1`):** escolhe um ponto de corte aleatório $c \in \{1, \dots, N-1\}$ e copia os genes $[c, N-1]$ do segundo progenitor.
  - **Uniforme (`rec = 2`):** para cada gene $i$, decide com probabilidade $0{,}5$ se herda o bit do primeiro ou do segundo progenitor.
- **Operadores de Mutação (`mutar`, aplicados por gene com probabilidade `pm`):**
  - **Inversão de bit (`mut = 1`):** inverte $x_i \leftarrow x_i \oplus 1$.
  - **Troca de posição (`mut = 2`):** troca $x_i$ com uma posição aleatória $x_j$.

### 3.4 Abordagens Híbridas (`alg = h1` e `alg = h2`)

Combinando a melhor configuração da pesquisa local (`viz = 2`) com o melhor Algoritmo Genético (`pm = 0.01`, torneio binário `sel = 1`, recombinação uniforme `rec = 2`, mutação por inversão `mut = 1`, `pop = 100`, `ger = 500`, `rep = 1`), foram implementadas duas abordagens meméticas com Trepa-Colinas *First-Choice* (`local(..., 200, 0)`):

- **Híbrido 1 (`h1` — melhoria da população inicial):** aplica 200 iterações de Trepa-Colinas a cada um dos `pop` indivíduos gerados inicialmente, iniciando a evolução a partir de uma população composta por ótimos locais de elevada qualidade.
- **Híbrido 2 (`h2` — refinamento periódico da elite):** aplica 200 iterações de Trepa-Colinas apenas ao melhor indivíduo da população a cada 10 gerações (`g % 10 == 0`), refinando o líder populacional ao longo da evolução.

---

## 4. Opções de Implementação

- **Limites estáticos e eficiência:** o programa utiliza vetores estáticos dimensionados para `MAXN = 500`, `MAXM = 2000` e `MAXPOP = 500`, evitando alocações dinâmicas repetidas no ciclo interno e garantindo compatibilidade com os limites do enunciado.
- **Reprodutibilidade com inícios aleatórios distintos:** em cada execução $r \in \{1, \dots, 10\}$, a semente do gerador pseudoaleatório é inicializada com `srand(1000 + r * 7919)`. Isto assegura 10 arranques independentes distintos (*random start*) por configuração e total reprodutibilidade entre experiências.
- **Orçamento equilibrado nos algoritmos base:** para permitir comparações justas, a configuração base da pesquisa local utiliza `it = 50000` iterações (totalizando $50\,001$ avaliações com a solução inicial), enquanto o algoritmo genético base usa `pop = 100` e `ger = 500` (totalizando $100 + 500 \times 99 = 49\,600$ avaliações, dado que o indivíduo de elite não é reavaliado).
- **Registo tabular no CSV (`resultados.csv`):** o programa grava uma linha por execução com todos os campos da estrutura `Par`. Como consequência, nos registos de `ga`, `h1` e `h2` aparecem valores preenchidos nas colunas `it`, `t0`, `tf` e `alfa` (e nas linhas de `hc`/`sa` aparecem `pop`, `ger`, `sel`, `rec`, `mut`, `pc` e `pm`). Estes valores correspondem apenas aos valores por omissão da função `base()`, gravados uniformemente no CSV para manter um esquema tabular fixo, mas não são utilizados pelo algoritmo em causa.

---

## 5. Estudo Experimental

### 5.1 Instâncias de Teste, Critério de Seleção e Métricas

O estudo foi conduzido sobre as quatro instâncias disponibilizadas, realizando 10 execuções independentes para cada uma das 26 configurações (`T01` a `T26`, num total de $1\,040$ execuções registadas em `resultados.csv` e consolidadas em `estudo_experimental.xlsx`):

| Instância | $N$ (projetos) | $M$ (incompatibilidades) | Densidade do grafo | Ótimo conhecido |
| :--- | :---: | :---: | :---: | :---: |
| `projets_10.txt` | 10 | 4 | 8,9% | 530 |
| `projets_30.txt` | 30 | 218 | 50,1% | 429 |
| `projets_70.txt` | 70 | 724 | 30,0% | 805 |
| `projets_150.txt` | 150 | 1118 | 10,0% | 2442 |

Note-se que `projets_30.txt` é a instância mais densamente restringida (50,1% de todos os pares são incompatíveis), enquanto `projets_150.txt` possui o maior espaço de procura ($2^{150}$ estados).

O critério global utilizado para selecionar a melhor configuração de cada família (Pesquisa Local e Algoritmo Genético) foi a **maior média da percentagem do ótimo obtida ao longo das 4 instâncias**:

$$\overline{\%_{\text{ótimo}}} = \frac{1}{4}\sum_{i=1}^{4} \frac{\text{Média}_i}{\text{Ótimo}_i} \times 100$$

Em todas as experiências seguiu-se uma estratégia *one-factor-at-a-time* (um fator de cada vez a partir da configuração base), avaliando ainda: **Melhor** válido, **Taxa de sucesso** (fração de execuções em 10 que atingiram o ótimo), **Média e Desvio-padrão**, **Distância ao ótimo (%)** ($100 - \%_{\text{ótimo}}$) e **% Inválidas** (soluções geradas com $\text{viol} > 0$ antes da reparação).

### 5.2 Resultados da Pesquisa Local — Trepa-Colinas (`T01`–`T06`)

Configuração base (`T01`): `viz = 1`, `it = 50000`, `iguais = 1`, `rep = 1`.

| Teste | Configuração | $\overline{\%_{\text{ótimo}}}$ (4 inst.) | $N=10$ (Ót=530) | $N=30$ (Ót=429) | $N=70$ (Ót=805) | $N=150$ (Ót=2442) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| | | | Média ± DP (Sucesso \| Dist.) | Média ± DP (Sucesso \| Dist.) | Média ± DP (Sucesso \| Dist.) | Média ± DP (Sucesso \| Dist. \| Inv.) |
| **T01** | Base (`viz=1, it=50000, rep=1`) | 94,34% | 530,00 ± 0,00 (10/10 \| 0,00%) | 410,90 ± 6,37 (1/10 \| 4,22%) | 691,60 ± 63,59 (1/10 \| 14,09%) | 2335,80 ± 54,23 (0/10 \| 4,35% \| 78,0%) |
| **T02** | `it = 500` | 94,22% | 530,00 ± 0,00 (10/10 \| 0,00%) | 410,90 ± 6,37 (1/10 \| 4,22%) | 691,60 ± 63,59 (1/10 \| 14,09%) | 2324,70 ± 63,21 (0/10 \| 4,80% \| 78,7%) |
| **T03** | `it = 2000` | 94,34% | 530,00 ± 0,00 (10/10 \| 0,00%) | 410,90 ± 6,37 (1/10 \| 4,22%) | 691,60 ± 63,59 (1/10 \| 14,09%) | 2335,80 ± 54,23 (0/10 \| 4,35% \| 77,9%) |
| **T04** | `viz = 2`, `iguais = 0` | **98,11%** | 530,00 ± 0,00 (10/10 \| 0,00%) | **429,00 ± 0,00 (10/10 \| 0,00%)** | 758,20 ± 35,34 (0/10 \| 5,81%) | **2399,00 ± 44,26 (2/10 \| 1,76% \| 99,8%)** |
| **T05** | `viz = 2`, `iguais = 1` | **98,11%** | 530,00 ± 0,00 (10/10 \| 0,00%) | **429,00 ± 0,00 (10/10 \| 0,00%)** | 758,20 ± 35,34 (0/10 \| 5,81%) | **2399,00 ± 44,26 (2/10 \| 1,76% \| 99,8%)** |
| **T06** | `rep = 0` (Penalização) | 69,38% | 468,80 ± 56,86 (1/10 \| 11,55%) | 268,40 ± 92,11 (0/10 \| 37,44%) | 508,50 ± 80,91 (0/10 \| 36,83%) | 1547,00 ± 117,67 (0/10 \| 36,65% \| 81,3%) |

#### Análise crítica do Trepa-Colinas

1. **Por que o Trepa-Colinas estagna:**  
   Os testes `T01`, `T02` e `T03` demonstram de forma inequívoca a estagnação prematura do Trepa-Colinas. Em $N=30$ e $N=70$, os resultados obtidos com `it=500`, `it=2000` e `it=50000` são **rigorosamente idênticos** em todas as 10 execuções (médias de `410,90` e `691,60`). Em $N=150$, há uma pequena melhoria entre 500 e 2000 iterações (`2324,70` para `2335,80`), mas nenhuma alteração entre 2000 e 50 000 iterações.  
   Isto ocorre porque o Trepa-Colinas *First-Choice* aceita apenas movimentos que não piorem a aptidão ($d \ge 0$). Assim que atinge um **ótimo local** — uma solução em que nenhuma perturbação elementar de vizinhança melhora o benefício — o algoritmo fica preso nesse pico, desperdiçando as restantes dezenas de milhares de iterações sem conseguir atravessar vales de menor aptidão para alcançar ótimos superiores.

2. **Por que a troca (`viz = 2`) supera a inversão de um bit (`viz = 1`) na pesquisa local:**  
   Com reparação ativa, qualquer solução corrente $s$ é um conjunto independente **maximal**: todos os projetos a `0` colidem com pelo menos um projeto a `1`.
   - Em `viz = 1`, se o bit invertido for um `1` ($1 \to 0$), a solução resultante é válida, não aciona `reparar`, e o seu benefício diminui em $V_i$ ($d < 0$), sendo imediatamente rejeitada pelo Trepa-Colinas. Se o bit invertido for um `0` ($0 \to 1$), o projeto entra em conflito e `reparar` apenas o mantém se o seu benefício superar o do projeto incompatível (substituição $1$-por-$1$ restrita a pares diretamente conflituantes).
   - Em `viz = 2`, o movimento **força a saída** de um projeto selecionado $i$ (mesmo que tenha benefício individual elevado) e introduz um candidato $j$. Ao detetar conflito na quase totalidade das tentativas (explicando as taxas de **96,8% a 99,8%** pré-reparação em $N \ge 30$), a função `reparar` não só resolve eventuais choques de $j$ como **preenche automaticamente todos os outros projetos compatíveis libertados pela saída de $i$**. Uma única iteração de `viz = 2` consegue assim realizar trocas **1-por-k** (remover 1 projeto grande para acomodar 2 ou mais projetos menores cuja soma é superior), elevando a taxa de sucesso em $N=30$ de **1/10 para 10/10** e subindo a média global nas 4 instâncias de **94,34% para 98,11%**.

3. **Por que a reparação ganha à penalização (`T01` vs. `T06`):**  
   Na penalização (`T06`), sempre que um movimento ativa um projeto incompatível, a aptidão cai abruptamente em $\max V + 1$. Como `viz = 1` em grafos com restrições densas ($N \ge 30$) gera mais de **81% de movimentos para o estado inválido** ($0 \to 1$), a maioria dos vizinhos recebe aptidão muito inferior à da solução corrente e é rejeitada. Sem o mecanismo construtivo da reparação para preencher os projetos compatíveis livres, o algoritmo oscila em subconjuntos pequenos e esparsos: a média global cai para **69,38%** do ótimo, com **0/10** ótimos em $N=30, 70, 150$ e desvio-padrão de `117,67` em $N=150$.

4. **Aceitação de soluções de qualidade igual (`T04` vs. `T05`):**  
   Com `viz = 2`, `iguais = 0` e `iguais = 1` obtiveram exatamente os mesmos valores finais em todas as instâncias, indicando que empates exatos após reparação ($d = 0$) são raros ou não alteraram os ótimos locais atingidos.

---

### 5.3 Resultados da Recristalização Simulada (`T07`–`T13`)

Configuração base (`T07`): `viz = 1`, `t0 = 100`, `tf = 0.1`, `alfa = 0.999`, `it = 50000`, `rep = 1`.

| Teste | Configuração | $\overline{\%_{\text{ótimo}}}$ (4 inst.) | $N=10$ (Ót=530) | $N=30$ (Ót=429) | $N=70$ (Ót=805) | $N=150$ (Ót=2442) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **T07** | Base (`viz=1, t0=100, tf=0.1, alfa=0.999`) | 96,83% | 530,00 (10/10 \| 0,00%) | **429,00 (10/10 \| 0,00%)** | 737,60 ± 42,45 (0/10 \| 8,37%) | 2337,20 ± 16,72 (0/10 \| 4,29%) |
| **T08** | **`viz = 2` (Melhor Pesquisa Local)** | **99,67%** | 530,00 (10/10 \| 0,00%) | **429,00 (10/10 \| 0,00%)** | **805,00 ± 0,00 (10/10 \| 0,00%)** | **2409,30 ± 21,21 (1/10 \| 1,34%)** |
| **T09** | `t0 = 10` | 94,37% | 530,00 (10/10 \| 0,00%) | 411,00 ± 6,32 (1/10 \| 4,20%) | 702,10 ± 55,87 (0/10 \| 12,78%) | 2306,30 ± 77,39 (0/10 \| 5,56%) |
| **T10** | `t0 = 1000` | 98,09% | 530,00 (10/10 \| 0,00%) | 429,00 (10/10 \| 0,00%) | 773,70 ± 18,99 (0/10 \| 3,89%) | 2350,10 ± 21,27 (0/10 \| 3,76%) |
| **T11** | `tf = 1` | 96,83% | 530,00 (10/10 \| 0,00%) | 429,00 (10/10 \| 0,00%) | 737,60 ± 42,45 (0/10 \| 8,37%) | 2337,20 ± 16,72 (0/10 \| 4,29%) |
| **T12** | `alfa = 0.99` | 94,91% | 530,00 (10/10 \| 0,00%) | 417,00 ± 10,33 (4/10 \| 2,80%) | 710,20 ± 57,25 (0/10 \| 11,78%) | 2300,90 ± 63,68 (0/10 \| 5,78%) |
| **T13** | `alfa = 0.9999` | 98,79% | 530,00 (10/10 \| 0,00%) | 429,00 (10/10 \| 0,00%) | 790,00 ± 0,00 (0/10 \| 1,86%) | 2369,40 ± 20,18 (0/10 \| 2,97%) |

#### Análise crítica da Recristalização Simulada

- **Escape de ótimos locais e combinação com `viz = 2`:** comparando `T07` com `T01` (ambos com `viz=1`), a aceitação probabilística de piorias resolve $N=30$ em 10/10 execuções (`96,83%` vs `94,34%`). Ao combinar a Recristalização Simulada com a vizinhança de troca (`T08`), obtém-se a **melhor pesquisa local** de todo o estudo (**99,67%** do ótimo em média nas 4 instâncias), atingindo **10/10** ótimos em $N=10, 30$ e $70$ (`805,00 ± 0,00`) e `2409,30` em $N=150$ (distância `1,34%`, **1/10** no ótimo `2442`).
- **Efeito dos parâmetros térmicos:**
  - Temperatura inicial reduzida (`t0 = 10`, `T09`) ou arrefecimento rápido (`alfa = 0.99`, `T12`, onde $T$ atinge $t_f$ por volta da iteração 687) aproximam a RS de um Trepa-Colinas simples, reduzindo a média global para `94,37%` e `94,91%`.
  - Arrefecimento lento (`alfa = 0.9999`, `T13`, onde $T$ termina em $\approx 0{,}67$) e `t0 = 1000` (`T10`) permitem maior exploração com `viz=1` (`98,79%` e `98,09%` globais).
  - `tf = 1` (`T11`) obteve exatamente os mesmos benefícios finais que `tf = 0.1` (`T07`), pois os benefícios são inteiros e, para diferenças típicas $d \le -5$, $e^{-5/1} \approx 0{,}0067$ já torna a aceitação de piorias residual.

---

### 5.4 Resultados do Algoritmo Genético (`T14`–`T24`)

Configuração base (`T14`): `pop=100`, `ger=500`, `pc=0.8`, `pm=0.002`, `sel=1` (torneio), `rec=2` (uniforme), `mut=1` (inversão), `rep=1`.  
Em `projets_10.txt` e `projets_30.txt`, todas as variantes com reparação (`T14`–`T23`) atingiram **10/10** ótimos (`530,00` e `429,00`, `0,00%` de distância). A tabela seguinte resume a média global nas 4 instâncias e o desempenho detalhado em $N=70$ e $N=150$:

| Teste | Fator alterado | $\overline{\%_{\text{ótimo}}}$ (4 inst.) | $N=70$ (Ót=805) | | | $N=150$ (Ót=2442) | | | |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| | | | Sucesso | Média ± DP | Dist. | Melhor | Sucesso | Média ± DP | Dist. |
| **T14** | Base (`pop=100, ger=500, torneio, unif., inv.`) | 99,45% | 6/10 | 797,70 ± 10,14 | 0,91% | 2442 | 1/10 | 2410,00 ± 13,06 | 1,31% |
| **T15** | `pop = 50, ger = 1000` | 99,29% | 4/10 | 793,40 ± 11,17 | 1,44% | 2430 | 0/10 | 2408,20 ± 28,40 | 1,38% |
| **T16** | `pop = 200, ger = 250` | 99,62% | 7/10 | 800,50 ± 7,25 | 0,56% | 2430 | 0/10 | **2418,90 ± 7,67** | **0,95%** |
| **T17** | `pc = 0.5` | 99,42% | 6/10 | 796,80 ± 11,75 | 1,02% | 2442 | 1/10 | 2410,10 ± 25,02 | 1,31% |
| **T18** | `pc = 1.0` | 99,42% | 4/10 | 795,10 ± 9,57 | 1,23% | 2430 | 0/10 | 2414,90 ± 12,11 | 1,11% |
| **T19** | `pm = 0.001` | 99,43% | 6/10 | 798,50 ± 9,59 | 0,81% | 2422 | 0/10 | 2406,40 ± 19,78 | 1,46% |
| **T20** | **`pm = 0.01` (Melhor AG)** | **99,72%** | **10/10** | **805,00 ± 0,00** | **0,00%** | 2422 | 0/10 | 2414,90 ± 7,95 | 1,11% |
| **T21** | `sel = 2` (Roleta) | 99,36% | 4/10 | 795,50 ± 9,42 | 1,18% | 2422 | 0/10 | 2408,40 ± 14,53 | 1,38% |
| **T22** | `rec = 1` (1 ponto) | 99,39% | 6/10 | 797,20 ± 12,16 | 0,97% | 2422 | 0/10 | 2405,80 ± 12,64 | 1,48% |
| **T23** | `mut = 2` (Mutação por troca) | 99,60% | 7/10 | 801,70 ± 5,31 | 0,41% | **2442** | **1/10** | 2413,20 ± 18,93 | 1,18% |
| **T24** | `rep = 0` (Penalização) | 90,92% | 0/10 | 675,20 ± 64,64 | 16,12% | 2392 | 0/10 | 2035,60 ± 181,76 | 16,64% |

#### Análise crítica do Algoritmo Genético

- **Escolha do melhor AG (`T20`, `pm = 0.01` com torneio):** segundo o critério da maior média da percentagem do ótimo nas 4 instâncias, o `T20` lidera com **99,72%** (`100%` em $N=10, 30$ e $70$ com `10/10` execuções ótimas, e `98,89%` em $N=150$ com baixo desvio `7,95`). Uma taxa de mutação mais elevada (`pm = 0.01`) injeta diversidade contínua na população (compensando a convergência dos indivíduos reparados) e, combinada com `reparar` (que reconstrói soluções maximais a partir dos cromossomas perturbados, mesmo gerando `47,0%` e `70,4%` de pré-reparação inválidas), evita a estagnação prematura.
- **População vs. Gerações:** `pop = 200, ger = 250` (`T16`) ficou logo em segundo lugar (`99,62%` global), alcançando a maior média isolada em $N=150$ (`2418,90 ± 7,67`), porque populações maiores preservam mais blocos construtivos distintos no arranque. Pelo contrário, `pop = 50` (`T15`) perdeu diversidade (`99,29%`).
- **Comparação dos operadores genéticos:**
  - **Torneio (`T14`) vs. Roleta (`T21`):** o torneio binário superou a roleta no indicador global (`99,45%` vs `99,36%`), pois mantém pressão seletiva estável mesmo quando a população converge para benefícios próximos.
  - **Recombinação uniforme (`T14`) vs. 1 ponto (`T22`):** a uniforme foi ligeiramente superior (`99,45%` vs `99,39%`), por não depender da ordenação posicional dos projetos no cromossoma.
  - **Mutação por troca (`T23`) vs. inversão (`T14`):** embora a afirmação *"a troca supera a inversão"* se refira às vizinhanças da pesquisa local (`viz=2` vs `viz=1`), também no operador genético de mutação a troca (`T23`) alcançou excelente média global (**99,60%**, `7/10` em $N=70$ e `1/10` ótimo em $N=150$) com apenas `7,23%` e `12,97%` de inválidas, ficando atrás do `T20` (`99,72%`) no critério global.
- **Reparação vs. Penalização (`T14` vs. `T24`):** a penalização (`T24`) cai para **90,92%** de média global (`5/10` em $N=30$ e `0/10` em $N=70, 150$), confirmando a superioridade da reparação também nos algoritmos evolutivos.

---

### 5.5 Comparação Final e Custo Computacional

Os métodos híbridos (`T25` e `T26`) foram construídos combinando a configuração vencedora do AG (`T20`: `pm = 0.01`, torneio `sel = 1`, uniforme `rec = 2`, inversão `mut = 1`, `rep = 1`) com a vizinhança vencedora da pesquisa local (`viz = 2`). A tabela seguinte compara os **4 melhores métodos** do estudo:

| Método | $\overline{\%_{\text{ótimo}}}$ (4 inst.) | Avaliações / exec. | Tempo em $N=150$ (10 exec.) | $N=10$ (Ót=530) | $N=30$ (Ót=429) | $N=70$ (Ót=805) | $N=150$ (Ót=2442) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| | | | | Dist. \| Sucesso | Dist. \| Sucesso | Dist. \| Sucesso | Média ± DP \| Dist. \| Sucesso |
| **RS `viz=2` (`T08`)** | 99,67% | $50\,001$ | 25,95 s (2,60 s/exec.) | 0,00% \| 10/10 | 0,00% \| 10/10 | 0,00% \| 10/10 | 2409,30 ± 21,21 \| 1,34% \| 1/10 |
| **AG `pm=0.01` (`T20`)** | 99,72% | $49\,600$ | **21,10 s** (2,11 s/exec.) | 0,00% \| 10/10 | 0,00% \| 10/10 | 0,00% \| 10/10 | 2414,90 ± 7,95 \| 1,11% \| 0/10 |
| **Híbrido 1 (`T25`)** | **99,99%** | **$69\,600$** | 36,96 s (3,70 s/exec.) | 0,00% \| 10/10 | 0,00% \| 10/10 | 0,00% \| 10/10 | **2440,80 ± 3,79 \| 0,05% \| 9/10** |
| **Híbrido 2 (`T26`)** | 99,77% | $59\,600$ | 26,30 s (2,63 s/exec.) | 0,00% \| 10/10 | 0,00% \| 10/10 | 0,00% \| 10/10 | 2419,20 ± 18,86 \| 0,93% \| 3/10 |

#### Discussão sobre Hibridação e Custo Computacional

1. **Superioridade do Híbrido 1 (`h1`):**  
   Os dois híbridos atingiram **10/10** ótimos nas instâncias de 10, 30 e 70 projetos, diferenciando-se na instância mais exigente (`projets_150.txt`). O **Híbrido 1** destacou-se claramente como o melhor método global: obteve **99,99%** do ótimo em média nas 4 instâncias e, em $N=150$, alcançou média **`2440,80`** (a apenas **0,05%** do ótimo `2442`), desvio-padrão mínimo (`3,79`) e **9/10** execuções no ótimo global — contra `1/10` da Recristalização Simulada (`T08`) e `0/10` do AG puro (`T20`). Melhorar cada indivíduo da população inicial com 200 iterações de Trepa-Colinas (`viz=2`) garante que a recombinação e a mutação (`pm=0.01`) operam desde o início sobre ótimos locais de elevada qualidade.

2. **Híbrido 2 (`h2`) vs. Híbrido 1:**  
   O **Híbrido 2** melhorou o AG puro em $N=150$ (subindo a média para `2419,20` e a taxa de sucesso de `0/10` para `3/10`), mas ficou abaixo do Híbrido 1 porque refinar apenas o melhor indivíduo de 10 em 10 gerações concentra a intensificação numa única linhagem, podendo acentuar a perda de diversidade quando esse indivíduo domina o torneio.

3. **Custo Computacional (Avaliações e Tempo de Execução):**  
   Reconhecer o custo computacional é essencial para uma comparação justa:
   - `T08` (`RS viz=2`) realiza $50\,001$ avaliações; `T20` (`AG pm=0.01`) realiza $49\,600$ avaliações.
   - **`Híbrido 1` (`T25`)** realiza $100 \times (1 + 200) + 500 \times 99 = 69\,600$ avaliações (**+40,3%** face ao `T20`), demorando **36,96 s** para 10 execuções em $N=150$ (**+75,2%** tempo face aos 21,10 s do `T20`).
   - **`Híbrido 2` (`T26`)** realiza $100 + 50 \times 200 + 500 \times 99 = 59\,600$ avaliações (**+20,2%** face ao `T20`), demorando **26,30 s** (+24,6% tempo).  

   O acréscimo de tempo do `h1` é mais do que proporcional ao número de avaliações porque a pesquisa local com `viz=2` gera maior fração de estados pré-reparação inválidos (`80,1%` globais em `h1` contra `70,4%` em `T20`), acionando com mais frequência a função `reparar` ($O(N \cdot M)$). Ainda assim, `3,70 s` por execução para atingir `9/10` vezes o ótimo global em 150 projetos representa um compromisso custo-qualidade altamente favorável.

### 5.6 Limitações do Estudo

1. **Afinação um fator de cada vez (*One-Factor-at-a-Time*):** os testes `T01`–`T26` variam um parâmetro isolado a partir da configuração base, não explorando interações entre melhorias distintas (por exemplo, combinar simultaneamente `pop=200`, `pm=0.01` e `mut=2` no AG).
2. **Seleção de parâmetros nas mesmas instâncias da comparação final:** os melhores parâmetros da pesquisa local (`viz=2`) e do AG (`pm=0.01`, torneio) foram escolhidos com base no desempenho sobre as mesmas 4 instâncias usadas depois para avaliar os híbridos, o que pode introduzir algum viés de adaptação específico a este conjunto de instâncias.
3. **Número de execuções por teste (10 execuções):** embora cumpra o mínimo do enunciado, uma amostra de 10 execuções por configuração limita a precisão estatística em instâncias estocásticas maiores e não permite aplicar testes de hipóteses com elevado poder estatístico.

---

## 6. Conclusões

O trabalho cumpriu integralmente os objetivos propostos, comparando pesquisa local, algoritmo genético e duas abordagens híbridas para a Seleção de Projetos Incompatíveis:

1. **Tratamento de restrições:** a **reparação** supera claramente a penalização (`94,34%` vs `69,38%` no Trepa-Colinas e `99,45%` vs `90,92%` no AG), ao transformar soluções inválidas em conjuntos independentes maximais sem bloquear a pesquisa.
2. **Estrutura de vizinhança na pesquisa local:** a **troca (`viz=2`)** supera a inversão de um bit (`viz=1`) porque, combinada com a reparação, realiza substituições múltiplas (*1-por-k*) capazes de ultrapassar ótimos locais em que o Trepa-Colinas com `viz=1` estagna antes das 2000 iterações.
3. **Desempenho comparativo:** a **Recristalização Simulada (`T08`, `99,67%`)** e o **Algoritmo Genético (`T20`, `99,72%`)** resolvem perfeitamente as instâncias até $N=70$, mas ficam aquém do ótimo na maioria das execuções em $N=150$.
4. **Vantagem da hibridação e rigor de custo:** o **Híbrido 1 (`T25`)** alcançou **99,99%** do ótimo em média nas 4 instâncias e **9/10** execuções ótimas em $N=150$ (`2440,80 ± 3,79`, distância `0,05%`), superando o Híbrido 2 (`99,77%`, `3/10` em $N=150$), mediante um custo computacional superior (`69 600` avaliações e `3,70 s` por execução em $N=150$).

---

## 7. Referências

- Enunciado do Trabalho Prático n.º 2 — *Problema de otimização: Seleção de Projetos Incompatíveis*, Introdução à Inteligência Artificial, 2026/2027.
- Russell, S., & Norvig, P. *Artificial Intelligence: A Modern Approach* (4.ª ed.). Pearson.
- Talbi, E.-G. *Metaheuristics: From Design to Implementation*. Wiley.
