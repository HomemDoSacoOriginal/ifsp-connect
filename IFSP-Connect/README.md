# IFSP Connect — Portal Acadêmico e Projeto Integrador (IFSP Campus Guarulhos)

Portal acadêmico desenvolvido na disciplina de **Desenvolvimento Front-End** do curso de **Bacharelado em Engenharia de Computação** do Instituto Federal de Educação, Ciência e Tecnologia de São Paulo (IFSP) — Campus Guarulhos, integrado à apresentação e documentação técnica do **Projeto Integrador (Piranômetro com Arduino e LDR)**.

---

## Identificação Acadêmica

- **Estudante Responsável (Entrega Individual IFSP Connect):** Giovani Santana Dias (`GU3082946`)
- **Curso:** Bacharelado em Engenharia de Computação — IFSP Campus Guarulhos
- **Integrantes do Grupo (Projeto Integrador):**
  - Giovani Santana Dias (`GU3082946`)
  - Guilherme Correia de Alencar Affonso (`GU3079805`)
  - Matheus Souza Galvão (`GU3082938`)
- **Professores Orientadores:**
  - Prof. Jordy — Circuitos Elétricos
  - Prof. Capelas — Elétrica 2
  - Prof.ª Lucineide — Desenvolvimento Front-End
- **Evento / Apresentação:** CONICT 2026

---

## Escopo Integrado no Repositório

1. **IFSP Connect (Entrega Individual):**
   - Website acadêmico completo estruturado com **HTML5 semântico**, **CSS3** (Box Model, Display e Posicionamento, Flexbox, CSS Grid e `@media print`) e **JavaScript ES6+**.
   - **Tema Claro / Escuro Automático:** sincronizado nativamente com as preferências do sistema operacional (`prefers-color-scheme`) via `<meta name="color-scheme">` e `window.matchMedia`, com opção de alternância manual e sincronização entre abas.
   - **Acessibilidade e Interatividade:** controle de tamanho de fonte (`A-` / `A` / `A+`), trilha de navegação (*Breadcrumbs*), busca dinâmica e filtros em tempo real, menu lateral retrátil, ordenação acessível de tabelas (`Intl.Collator`), lightbox de imagens, cópia rápida de e-mail e medidor de força de senha.

2. **Projeto Integrador (Aba `paginas/projeto.html` + `codigo-arduino/`):**
   - **Objetivo:** construir e testar um sistema eletrônico e computacional capaz de medir a irradiância com **piranômetro baseado em sensor LDR**, realizando testes comparativos com lâmpada artificial e luz solar.
   - **Participação de Giovani Santana Dias (`GU3082946`):**
     - Programação do Arduino (C/C++) e lógica de medição/calibração com o sensor LDR (`A8`);
     - Garantia da integridade dos circuitos elétricos e controle gradual das 4 fileiras de LEDs (16 LEDs com resistores de proteção);
     - Montagem prática completa do circuito na maquete, execução de solda, organização dos jumpers e layout físico da maquete;
     - Parte da integração entre Java/JavaScript e C/C++ para comunicação Serial/Wi-Fi em JSON com o site;
     - Melhoria no desenvolvimento e código do minigame acoplado ao sistema e ao site (`projeto_final.ino` / interface web).

---

## Documentação das Variáveis do Sistema

### Variáveis de Design e Tema (`css/estilo.css` — `:root`)
| Variável CSS | Função | Tema Claro | Tema Escuro |
|---|---|---|---|
| `--bg-page` | Fundo principal da página | `#F4F7F5` | `#0B1917` |
| `--bg-surface` | Fundo dos cartões e painéis | `#FFFFFF` | `#122623` |
| `--bg-subtle` | Fundo de subáreas, inputs e listas | `#F8FAF9` | `#18322E` |
| `--text-main` | Cor principal do texto | `#0F2926` | `#ECF3F1` |
| `--text-muted` | Textos secundários e legendas | `#4A635E` | `#9CB5AF` |
| `--brand-dark` | Verde escuro institucional / hover | `#00322E` | `#ECF3F1` |
| `--brand-green` | Verde principal acessível | `#2E6F18` | `#7CE34F` |
| `--brand-lime` | Destaque institucional de contraste | `#BEF102` | `#BEF102` |
| `--border-subtle` | Contornos finos e neutros | `#E2ECE8` | `#23423D` |

### Variáveis JavaScript (`js/app.js`)
| Constante / Variável | Finalidade |
|---|---|
| `CHAVE_TEMA_STORAGE` (`'ifsp_connect_tema'`) | Persiste override manual `'dark'` / `'light'` (ausente = segue automaticamente o Sistema Operacional). |
| `CHAVE_FONTE_STORAGE` (`'ifsp_connect_fonte'`) | Persiste acessibilidade de tamanho de fonte (`14px`, `16px`, `18.5px`). |
| `CHAVE_MENU_STORAGE` (`'ifsp_connect_menu_recolhido'`) | Memoriza o estado retrátil do menu lateral no desktop. |
| `LIMITE_TABLET_PX` (`1080`) | Ponto de quebra do layout CSS Grid para tablets e celulares. |

### Variáveis do Arduino, LDR, LEDs e Minigame (`codigo-arduino/`)
| Variável (C/C++) | Arquivo | Função |
|---|---|---|
| `PINO_LDR` (`A8`) | `projeto_ldr_mega.ino` | Entrada analógica conectada ao divisor com LDR e resistor de 10 kΩ. |
| `PINOS_LEDS[4][4]` (`22..52`) | `projeto_ldr_mega.ino` | Matriz das 4 fileiras de LEDs (Branco, Laranja, Amarelo e Verde) com resistores de 330 Ω. |
| `pisoEscuro` (`25`) | `projeto_ldr_mega.ino` | Piso calibrado equivalente a 0% de irradiância. |
| `limiteCalibrado` (`240`) | `projeto_ldr_mega.ino` | Teto calibrado equivalente a 100%, ajustável por comandos (`AUTO`, `UP`, `DOWN`, `MAX:valor`). |
| `porcentagemLuz`, `ledsVisuais`, `fileirasAcesas` | `projeto_ldr_mega.ino` | Valores calculados e enviados em JSON para atualização da interface e LEDs. |
| `modoAtual`, `score`, `vidas`, `limiar` | `projeto_final.ino` | Controle de estados e pontuação do minigame **Nave LDR** integrado ao LCD Shield. |

---

## Estrutura de Pastas

```text
IFSP-Connect/
├── index.html                                    # Página inicial do IFSP Connect
├── README.md                                     # Documentação do repositório GitHub
├── .gitignore                                    # Arquivos ignorados pelo Git
├── .nojekyll                                     # Publicação estática direta no GitHub Pages
├── css/
│   └── estilo.css                                # Folha de estilos principal (Grid, Flexbox, Variáveis, Print)
├── js/
│   └── app.js                                    # Tema automático SO, acessibilidade, filtros e ordenação
├── paginas/
│   ├── projeto.html                              # Aba do Projeto Integrador (grupo, professores, variáveis, vídeo)
│   ├── cursos.html                               # Grade de cursos, ordenação acessível e FAQ
│   ├── eventos.html                              # Agenda de eventos e CONICT 2026
│   ├── professores.html                          # Áreas de atuação docente
│   ├── multimidia.html                           # Vídeo institucional e podcast
│   ├── contato.html                              # Canais oficiais, cópia de e-mail e mensagem rápida
│   └── cadastro.html                             # Formulário com validação e medidor de força de senha
├── codigo-arduino/
│   ├── projeto_ldr_mega.ino                      # Firmware Arduino Mega + ESP8266 (16 LEDs + LDR + Wi-Fi)
│   └── projeto_final.ino                         # Firmware Monitor LDR + Minigame Nave LDR
├── imagens/                                      # Imagens e logotipo institucional
├── audio/                                        # Podcast acadêmico
└── video/                                        # Vídeos institucionais e demonstração prática do PI (projeto-integrador.mp4)
```
