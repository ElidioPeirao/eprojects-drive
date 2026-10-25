# Revisao 1.0.17

- CardReplacement.h: valida suporte e duplicatas, troca o ID na mascara e permuta os IDs antigo/novo na ordem completa. Mantem a posicao mesmo na segunda pagina e em perfis personalizados. Nenhuma estrutura persistida foi alterada.
- HmiGesture.h: distingue toque curto, arraste e toque de 2.000 ms. O disparo enquanto pressionado exige coordenadas recentes do tmDrag; o Release pode concluir o gesto se o loop ainda nao o detectou. Movimento cancela a pressao longa, que dispara uma vez por Press. Os tempos usam diferenca unsigned para rollover.
- Modo de substituicao na pagina sensores existente. A selecao e rascunho; Aplicar confere sessao, mascara, perfil e disponibilidade atuais antes de alterar estado. Salva mascara, perfil e ordem. Voltar ou navegar cancela. Queda da conexao cancela a substituicao.
- Depois do READY da pagina de substituicao, ativa sendxy para observar um novo Press. Acoes do seletor sao bloqueadas ate esse novo toque; o Release que abriu a pagina nao escolhe uma opcao por baixo do dedo. Esse comportamento foi verificado na integracao em codigo; a sequencia fisica precisa ser confirmada no hardware.
- Fontes, bitmaps, HMI e TFT preservados e conferidos por SHA-256 contra a 1.0.14. Somente firmware precisa de atualizacao.
- Preservados o popup de estatisticas, os reparos de numeros, as politicas de sensores e a navegacao/reconexao existentes.

## Evidencias
test_card_replacement_1_0_17.c: 70.200 trocas com ordem/perfil/capacidade preservados e rejeicoes sem mutacao; limiar de 2 s, disparo unico, coordenadas velhas, movimento e rollover. replacement_actual_1_0_17.cpp: funcoes reais de renderSelection/openReplacement e corpo de Aplicar extraidos do firmware; 384 linhas, modos normal/substituicao e online/offline, Aplicar/Voltar, pagina 2, suporte revalidado e persistencia capturada no harness. As guardas READY/sendxy/novo Press foram verificadas no fonte compilado.
17 programas C passaram. Renderizacao do painel: 108 quadros/373 regioes numericas. Popup: 155 quadros/620 regioes numericas para os 30 indicadores. Compilacao: 1.283.891 bytes de sketch; 62.824 bytes globais. Fontes compiladas comparadas antes de empacotar.

## Limite
Testes e compilacao em software concluidos. Ainda nao instalado nem validado fisicamente no display/veiculo nesta revisao.
