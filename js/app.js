/* ==========================================================================
   IFSP Connect — Script Principal de Interatividade Front-End (ES6+)
   Aluno: Giovani Santana Dias | Bacharelado em Engenharia de Computação
   ========================================================================== */

/* ==========================================================================
   VARIÁVEIS GLOBAIS DE CONFIGURAÇÃO E ESTADO (JavaScript)
   ========================================================================== */
const CHAVE_TEMA_STORAGE = 'ifsp_connect_tema';             // Salva override manual ('dark' | 'light')
const CHAVE_FONTE_STORAGE = 'ifsp_connect_fonte';           // Salva tamanho de fonte escolhido ('14px' | '16px' | '18.5px')
const CHAVE_MENU_STORAGE = 'ifsp_connect_menu_recolhido';   // Salva estado do menu lateral ('true' | 'false')
const LIMITE_TABLET_PX = 1080;                              // Breakpoint entre desktop 3 colunas e tablet

/* 1. Obter e Aplicar Tema (Automático do Sistema + Suporte a Override Manual) */
function obterPreferenciaSistema() {
    return window.matchMedia && window.matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light';
}

function obterTemaAtivo() {
    try {
        const salvo = localStorage.getItem(CHAVE_TEMA_STORAGE);
        if (salvo === 'dark' || salvo === 'light') {
            return salvo;
        }
    } catch (_) {}
    return obterPreferenciaSistema();
}

function aplicarTema(tema, modo = 'auto') {
    const html = document.documentElement;
    if (modo === 'manual') {
        html.setAttribute('data-theme', tema);
        try {
            localStorage.setItem(CHAVE_TEMA_STORAGE, tema);
        } catch (_) {}
    } else if (modo === 'sistema') {
        html.removeAttribute('data-theme');
        try {
            localStorage.removeItem(CHAVE_TEMA_STORAGE);
        } catch (_) {}
    } else {
        html.setAttribute('data-theme', tema);
    }
    atualizarTextoBotaoTema();
}

/* Aplicação inicial imediata */
(function() {
    let salvo = null;
    try {
        salvo = localStorage.getItem(CHAVE_TEMA_STORAGE);
        const fonteSalva = localStorage.getItem(CHAVE_FONTE_STORAGE);
        if (fonteSalva) {
            document.documentElement.style.fontSize = fonteSalva;
        }
    } catch (_) {}

    if (salvo === 'dark' || salvo === 'light') {
        document.documentElement.setAttribute('data-theme', salvo);
    } else {
        document.documentElement.setAttribute('data-theme', obterPreferenciaSistema());
    }
})();

/* Escuta em tempo real mudanças no tema do sistema operacional */
if (window.matchMedia) {
    window.matchMedia('(prefers-color-scheme: dark)').addEventListener('change', (e) => {
        let salvo = null;
        try { salvo = localStorage.getItem(CHAVE_TEMA_STORAGE); } catch (_) {}
        if (!salvo) {
            aplicarTema(e.matches ? 'dark' : 'light', 'auto');
            exibirToast(e.matches ? 'Modo escuro do sistema aplicado.' : 'Modo claro do sistema aplicado.');
        }
    });
}

/* Sincroniza tema entre abas abertas */
window.addEventListener('storage', (e) => {
    if (e.key === CHAVE_TEMA_STORAGE) {
        if (e.newValue === 'dark' || e.newValue === 'light') {
            aplicarTema(e.newValue, 'auto');
        } else {
            aplicarTema(obterPreferenciaSistema(), 'sistema');
        }
    }
});

/* Alternância inteligente: salva override ao divergir do SO; volta a seguir o SO ao coincidir */
function alternarTema() {
    const temaRenderizado = document.documentElement.getAttribute('data-theme') || obterPreferenciaSistema();
    const temaDestino = temaRenderizado === 'dark' ? 'light' : 'dark';
    const temaSistema = obterPreferenciaSistema();

    if (temaDestino === temaSistema) {
        aplicarTema(temaDestino, 'sistema');
        document.documentElement.setAttribute('data-theme', temaDestino);
        exibirToast(`Tema restaurado para o padrão do sistema (${temaDestino === 'dark' ? 'escuro' : 'claro'}).`);
    } else {
        aplicarTema(temaDestino, 'manual');
        exibirToast(temaDestino === 'dark' ? 'Modo escuro ativado.' : 'Tema claro clean ativado.');
    }
}

function atualizarTextoBotaoTema() {
    const btn = document.getElementById('btnTemaToggle');
    if (!btn) return;
    const isDark = document.documentElement.getAttribute('data-theme') === 'dark';
    btn.textContent = isDark ? 'Tema Claro' : 'Modo Escuro';
}

document.addEventListener('DOMContentLoaded', () => {
    inicializarProgressoLeitura();
    inicializarControlesCabecalho();
    inicializarControleFonte();
    inicializarFiltrosEBusca();
    inicializarAcordeoes();
    inicializarLightboxImagens();
    inicializarFormularios();
    inicializarTempoLeitura();
    inicializarCopiaEmail();
    inicializarOrdenacaoTabelas();
});

/* 2. Barra de Progresso de Leitura no Topo */
function inicializarProgressoLeitura() {
    const barra = document.createElement('div');
    barra.className = 'progresso-leitura';
    document.body.prepend(barra);

    window.addEventListener('scroll', () => {
        const scrollTop = window.scrollY;
        const docHeight = document.documentElement.scrollHeight - window.innerHeight;
        const percentual = docHeight > 0 ? (scrollTop / docHeight) * 100 : 0;
        barra.style.width = `${Math.min(100, Math.max(0, percentual))}%`;
    }, { passive: true });
}

/* 3. Controles do Cabeçalho e Menu Lateral Retrátil */
function inicializarControlesCabecalho() {
    const header = document.querySelector('header');
    const paginaGrid = document.querySelector('.pagina-grid');
    const menuLateral = document.querySelector('.menu-lateral');
    if (!header || !paginaGrid || !menuLateral) return;

    const barraTopo = document.createElement('div');
    barraTopo.className = 'barra-topo-acoes';
    barraTopo.innerHTML = `
        <div class="grupo-acoes-topo">
            <button type="button" id="btnToggleMenu" class="btn-acao-topo" aria-label="Alternar menu lateral">
                Recolher Menu
            </button>
        </div>
        <div class="grupo-acoes-topo">
            <div class="grupo-fonte" aria-label="Acessibilidade: Ajustar tamanho do texto">
                <button type="button" class="btn-fonte" id="btnFonteMenor" title="Diminuir texto">A-</button>
                <button type="button" class="btn-fonte" id="btnFonteNormal" title="Tamanho padrão">A</button>
                <button type="button" class="btn-fonte" id="btnFonteMaior" title="Aumentar texto">A+</button>
            </div>
            <button type="button" id="btnTemaToggle" class="btn-acao-topo" aria-label="Alternar tema visual">
                Modo Escuro
            </button>
            <button type="button" id="btnImprimirPagina" class="btn-acao-topo" aria-label="Imprimir página">
                Imprimir
            </button>
        </div>
    `;
    header.prepend(barraTopo);
    atualizarTextoBotaoTema();

    const btnTema = document.getElementById('btnTemaToggle');
    if (btnTema) {
        btnTema.addEventListener('click', alternarTema);
    }

    const btnImprimir = document.getElementById('btnImprimirPagina');
    if (btnImprimir) {
        btnImprimir.addEventListener('click', () => window.print());
    }

    const btnMenu = document.getElementById('btnToggleMenu');
    let estadoMenuSalvo = null;
    try { estadoMenuSalvo = localStorage.getItem(CHAVE_MENU_STORAGE); } catch (_) {}

    if (estadoMenuSalvo === 'true' && window.innerWidth > LIMITE_TABLET_PX) {
        paginaGrid.classList.add('menu-recolhido');
        btnMenu.textContent = 'Mostrar Menu Lateral';
    }

    btnMenu.addEventListener('click', () => {
        if (window.innerWidth <= LIMITE_TABLET_PX) {
            menuLateral.scrollIntoView({ behavior: 'smooth', block: 'center' });
            exibirToast('Navegação rápida posicionada.');
            return;
        }
        const recolhido = paginaGrid.classList.toggle('menu-recolhido');
        try { localStorage.setItem(CHAVE_MENU_STORAGE, String(recolhido)); } catch (_) {}
        btnMenu.textContent = recolhido ? 'Mostrar Menu Lateral' : 'Recolher Menu';
    });

    /* Clona os links do menu lateral para oferecer navegação rápida no topo */
    const linksMenu = menuLateral.querySelectorAll('ul li a');
    if (linksMenu.length > 0 && !header.querySelector('.nav-topo-rapido')) {
        const navRapido = document.createElement('div');
        navRapido.className = 'nav-topo-rapido';
        linksMenu.forEach((link) => {
            const clone = link.cloneNode(true);
            navRapido.appendChild(clone);
        });
        header.appendChild(navRapido);
    }
}

/* 4. Controle de Acessibilidade de Tamanho de Fonte */
function inicializarControleFonte() {
    const btnMenor = document.getElementById('btnFonteMenor');
    const btnNormal = document.getElementById('btnFonteNormal');
    const btnMaior = document.getElementById('btnFonteMaior');

    function ajustarFonte(tamanho, rotulo) {
        document.documentElement.style.fontSize = tamanho;
        try { localStorage.setItem(CHAVE_FONTE_STORAGE, tamanho); } catch (_) {}
        exibirToast(`Tamanho do texto: ${rotulo}`);
    }

    if (btnMenor) btnMenor.addEventListener('click', () => ajustarFonte('14px', 'Reduzido'));
    if (btnNormal) btnNormal.addEventListener('click', () => ajustarFonte('16px', 'Padrão'));
    if (btnMaior) btnMaior.addEventListener('click', () => ajustarFonte('18.5px', 'Ampliado'));
}

/* 5. Busca Dinâmica em Tempo Real e Filtros por Categoria */
function inicializarFiltrosEBusca() {
    const inputsBusca = document.querySelectorAll('[data-busca-alvo]');
    inputsBusca.forEach((input) => {
        input.addEventListener('input', () => {
            const termo = input.value.trim().toLowerCase();
            const seletor = input.getAttribute('data-busca-alvo');
            const itens = document.querySelectorAll(seletor);

            itens.forEach((item) => {
                const texto = item.textContent.toLowerCase();
                item.style.display = texto.includes(termo) ? '' : 'none';
            });
        });
    });

    const chips = document.querySelectorAll('.chip-filtro');
    chips.forEach((chip) => {
        chip.addEventListener('click', () => {
            const grupo = chip.closest('.filtros-rapidos');
            if (grupo) {
                grupo.querySelectorAll('.chip-filtro').forEach((c) => c.classList.remove('ativo'));
            }
            chip.classList.add('ativo');

            const categoria = chip.getAttribute('data-filtro');
            const alvo = chip.getAttribute('data-alvo') || '.noticia-card, .card-item';
            const cartoes = document.querySelectorAll(alvo);

            cartoes.forEach((card) => {
                if (!categoria || categoria === 'todos') {
                    card.style.display = '';
                    return;
                }
                const badge = card.querySelector('.badge-tag');
                const textoBadge = badge ? badge.textContent.trim().toLowerCase() : '';
                const textoCard = card.textContent.toLowerCase();
                const corresponde = textoBadge.includes(categoria.toLowerCase()) || textoCard.includes(categoria.toLowerCase());
                card.style.display = corresponde ? '' : 'none';
            });
        });
    });
}

/* 6. Acordeões Interativos (FAQ e Dúvidas) */
function inicializarAcordeoes() {
    const botoes = document.querySelectorAll('.acordeao-pergunta');
    botoes.forEach((botao) => {
        botao.addEventListener('click', () => {
            const item = botao.closest('.acordeao-item');
            if (!item) return;
            const aberto = item.classList.toggle('aberto');
            const icone = botao.querySelector('.acordeao-icone');
            if (icone) {
                icone.textContent = aberto ? '−' : '+';
            }
        });
    });
}

/* 7. Lightbox para Visualização Ampliada de Imagens */
function inicializarLightboxImagens() {
    const imagens = document.querySelectorAll('main img');
    if (imagens.length === 0) return;

    const modal = document.createElement('div');
    modal.className = 'lightbox-modal';
    modal.innerHTML = `
        <div class="lightbox-conteudo">
            <img src="" alt="Visualização ampliada">
            <p class="lightbox-legenda"></p>
        </div>
    `;
    document.body.appendChild(modal);

    const imgModal = modal.querySelector('img');
    const legendaModal = modal.querySelector('.lightbox-legenda');

    imagens.forEach((img) => {
        img.addEventListener('click', () => {
            imgModal.src = img.src;
            imgModal.alt = img.alt;
            legendaModal.textContent = img.alt || 'IFSP Campus Guarulhos';
            modal.classList.add('ativo');
        });
    });

    modal.addEventListener('click', () => {
        modal.classList.remove('ativo');
    });

    document.addEventListener('keydown', (e) => {
        if (e.key === 'Escape') {
            modal.classList.remove('ativo');
        }
    });
}

/* 8. Validação Inteligente de Formulários e Medidor de Senha */
function inicializarFormularios() {
    const inputSenha = document.getElementById('senha');
    if (inputSenha) {
        const medidor = document.createElement('div');
        medidor.className = 'medidor-senha';
        medidor.innerHTML = '<div class="medidor-senha-barra" id="barraForcaSenha"></div>';
        const textoAjuda = document.createElement('span');
        textoAjuda.className = 'texto-ajuda-campo';
        textoAjuda.id = 'textoForcaSenha';
        textoAjuda.textContent = 'Digite ao menos 8 caracteres combinando letras e números.';

        inputSenha.parentNode.appendChild(medidor);
        inputSenha.parentNode.appendChild(textoAjuda);

        inputSenha.addEventListener('input', () => {
            const val = inputSenha.value;
            const barra = document.getElementById('barraForcaSenha');
            const info = document.getElementById('textoForcaSenha');
            let pontos = 0;
            if (val.length >= 6) pontos += 35;
            if (val.length >= 10) pontos += 25;
            if (/[A-Z]/.test(val) && /[0-9]/.test(val)) pontos += 25;
            if (/[^A-Za-z0-9]/.test(val)) pontos += 15;

            barra.style.width = `${Math.min(100, pontos)}%`;
            if (pontos < 40) {
                barra.style.backgroundColor = '#DC2626';
                info.textContent = 'Força da senha: Fraca';
            } else if (pontos < 75) {
                barra.style.backgroundColor = '#D97706';
                info.textContent = 'Força da senha: Moderada';
            } else {
                barra.style.backgroundColor = '#16A34A';
                info.textContent = 'Força da senha: Forte e Segura';
            }
        });
    }

    const formCadastro = document.getElementById('formCadastro');
    if (formCadastro) {
        formCadastro.addEventListener('submit', (e) => {
            e.preventDefault();
            const nome = formCadastro.querySelector('#nome') ? formCadastro.querySelector('#nome').value : 'Estudante';
            exibirToast(`Cadastro de ${nome} enviado com sucesso ao portal IFSP Connect!`);
            formCadastro.reset();
            const barra = document.getElementById('barraForcaSenha');
            if (barra) barra.style.width = '0%';
        });
    }

    const formContato = document.getElementById('formContato');
    if (formContato) {
        formContato.addEventListener('submit', (e) => {
            e.preventDefault();
            const nome = formContato.querySelector('#nome') ? formContato.querySelector('#nome').value : 'Estudante';
            exibirToast(`Mensagem de ${nome} recebida com sucesso! Obrigado pelo contato.`);
            formContato.reset();
        });
    }
}

/* 9. Tempo Estimado de Leitura em Artigos */
function inicializarTempoLeitura() {
    const artigos = document.querySelectorAll('article.card');
    artigos.forEach((artigo) => {
        const texto = artigo.textContent || '';
        const palavras = texto.trim().split(/\s+/).length;
        const minutos = Math.max(1, Math.ceil(palavras / 180));

        const meta = document.createElement('div');
        meta.className = 'meta-artigo';
        meta.innerHTML = `<span class="tempo-leitura">Tempo estimado de leitura: ~${minutos} min</span>`;
        const h2 = artigo.querySelector('h2');
        if (h2) {
            h2.insertAdjacentElement('afterend', meta);
        }
    });
}

/* 10. Cópia Rápida de E-mail (Clipboard API) */
function inicializarCopiaEmail() {
    const btnCopiar = document.getElementById('btnCopiarEmail');
    if (!btnCopiar) return;

    btnCopiar.addEventListener('click', () => {
        const email = btnCopiar.getAttribute('data-email') || 'giovani.dias@aluno.ifsp.edu.br';
        if (navigator.clipboard) {
            navigator.clipboard.writeText(email).then(() => {
                exibirToast('E-mail institucional copiado para a área de transferência!');
            }).catch(() => {
                exibirToast('E-mail: ' + email);
            });
        } else {
            exibirToast('E-mail: ' + email);
        }
    });
}

/* 11. Ordenação Acessível e Precisa de Tabelas (Intl.Collator + <button>) */
function inicializarOrdenacaoTabelas() {
    const collator = new Intl.Collator('pt-BR', { numeric: true, sensitivity: 'base' });
    const tabelas = document.querySelectorAll('table:not(.sem-ordenacao)');

    tabelas.forEach((tabela) => {
        const theadRow = tabela.tHead && tabela.tHead.rows[0];
        const tbody = tabela.tBodies[0];
        if (!theadRow || !tbody) return;

        const ths = Array.from(theadRow.cells);
        ths.forEach((th, indice) => {
            th.classList.add('ordenavel');
            th.setAttribute('scope', 'col');
            const textoColuna = th.textContent.trim();

            const btn = document.createElement('button');
            btn.type = 'button';
            btn.className = 'btn-sort-col';
            btn.setAttribute('aria-description', 'Ordenar coluna');
            btn.textContent = textoColuna;

            th.textContent = '';
            th.appendChild(btn);

            btn.addEventListener('click', () => {
                const direcao = th.getAttribute('aria-sort') === 'ascending' ? 'descending' : 'ascending';
                ths.forEach((t) => t.removeAttribute('aria-sort'));
                th.setAttribute('aria-sort', direcao);

                const fator = direcao === 'ascending' ? 1 : -1;
                const linhas = Array.from(tbody.rows);

                linhas.sort((linhaA, linhaB) => {
                    const txtA = (linhaA.cells[indice]?.textContent || '').trim();
                    const txtB = (linhaB.cells[indice]?.textContent || '').trim();

                    // Normaliza separador de milhar em valores como "3.800 horas"
                    const normA = txtA.replace(/\.(?=\d{3}\b)/g, '');
                    const normB = txtB.replace(/\.(?=\d{3}\b)/g, '');
                    return fator * collator.compare(normA, normB);
                });

                linhas.forEach((linha) => {
                    if (typeof tbody.moveBefore === 'function') {
                        tbody.moveBefore(linha, null);
                    } else {
                        tbody.appendChild(linha);
                    }
                });
                exibirToast(`Coluna "${textoColuna}" ordenada (${direcao === 'ascending' ? 'crescente' : 'decrescente'}).`);
            });
        });
    });
}

/* Utilitário de Notificação Toast */
let toastTimeout;
function exibirToast(mensagem) {
    let toast = document.querySelector('.toast-aviso');
    if (!toast) {
        toast = document.createElement('div');
        toast.className = 'toast-aviso';
        document.body.appendChild(toast);
    }
    toast.textContent = mensagem;
    toast.classList.add('visivel');

    clearTimeout(toastTimeout);
    toastTimeout = setTimeout(() => {
        toast.classList.remove('visivel');
    }, 3400);
}
