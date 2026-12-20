# Luma Chat

Aplicativo nativo de chat flutuante para Twitch, Windows 10 2004+ e Windows 11 x64. Um EXE só, sem Tauri, Electron ou runtime adicional. A versão atual vem exclusivamente de version.h.

## Uso

Digite o canal ou link da Twitch e clique em Conectar. O aplicativo é somente leitura; mensagens recebidas depois da conexão aparecem no chat.

- **Bandeja:** o gato branco fica na área de notificação do Windows, possivelmente dentro da seta de ícones ocultos. Clique no gato para restaurar a interface completa. Botão direito oferece Restaurar interface, Mostrar só chat, Configurações, Ocultar para a bandeja e Sair.
- **Fechar e minimizar:** recolhem o aplicativo para a bandeja; ele continua recebendo mensagens. Para encerrar, escolha Sair no menu da bandeja. Se o ícone não puder ser registrado, o aplicativo usa minimizar/fechar normais para não deixar uma janela inacessível.
- **Prévia:** mostra o chat compacto com fundo, seta para voltar e Ativar só chat para confirmar. O aviso de pausa fica no cabeçalho, sem cobrir comentários.
- **Só chat:** mantém apenas as mensagens transparentes, mesmo com foco. Clique nas mensagens não abre o painel. Restaure pela bandeja ou pelo atalho; não há seta escondida no canto.
- **Fundo por mensagem:** desenha um bloco único por comentário, mesmo com várias linhas. Pode ser desligado em Configurações para manter só letras e emotes.
- **Fundo / Texto:** ajustam a transparência do painel completo e o tamanho do chat. Arraste o topo da interface completa para mover e use as bordas para redimensionar.
- **Configurações:** abas Aparência, Atalhos e Ações. Para editar uma combinação, clique no botão de teclado à direita; X ou Esc cancela. Combinações duplicadas/ocupadas são recusadas e alterações válidas são salvas.
- **Atalhos padrão:** Ctrl+Shift+F8 alterna só chat, Ctrl+Shift+L libera/recupera o mouse, Ctrl+Shift+H oculta/mostra, F8 alterna só chat com foco. A bandeja também recupera o mouse se os cliques estiverem liberados.
- **Privado:** solicita WDA_EXCLUDEFROMCAPTURE e verifica o retorno do Windows. Confira a prévia do seu capturador antes de transmitir; a proteção depende do método de captura. OBS não foi testado nesta entrega.

Preferências em %LOCALAPPDATA%\LumaChat\settings.ini; histórico somente na memória, limitado a 400 mensagens. Privado e liberar mouse começam desligados. Feche versões anteriores para liberar atalhos e evitar várias instâncias.

## Emotes e aparência

Twitch, 7TV, BTTV e FFZ; imagens originais estáticas e animadas, pessoais 7TV restritos ao autor autorizado e modificadores FFZ. Comentários sem catálogo mantêm aliases em texto. Um 404 de catálogo de extensão não impede a conexão à Twitch. Rede por WinHTTP/WebSocket TLS, com reconexão e certificado validado pelo Windows.

Interface monocromática, Inter incorporada e gato branco em vetor. Pixels dos emotes e cores de autores recebidas da Twitch preservam suas cores. Janela centralizada ao abrir.

## Desenvolver e testar

Projeto ativo em D:\projetos\LumaChat. Visual Studio Build Tools 2022 com desktop C++ e Windows SDK. Execute build.cmd para gerar build\LumaChat.exe. Para compilação e regressão completas, execute tools\verify-release.ps1; o downloader de fixtures precisa de Python 3. Os testes de interface usam settings-test.ini, sem alterar as preferências normais.

Depois dos testes, python tools/release.py --deliveries CAMINHO gera o EXE versionado, fonte compactado, relatório e manifesto de entrega. O empacotador lê version.h, confere a versão numérica do EXE e recusa sobrescrever o mesmo EXE versionado com conteúdo diferente. dist contém os entregáveis; build e tests/results são descartáveis.

main.cpp contém janela/rede/composição; tray.h integra a bandeja; preferences_view.h desenha configurações; keybinds.h gerencia atalhos; version.h define a versão. CHANGELOG.md registra alterações e VERSIONING.md define a política MAJOR.MINOR.PATCH.

Diagnósticos: --ui-test roda integração e encerra; --feature-test --sandbox mostra mensagens locais com emotes e quebras de linha; --channel-audit --capture-test --sandbox conecta a theaquarelly com sondas locais e verifica captura. Nenhum teste publica mensagens na Twitch. Use sem parâmetros no dia a dia.

Atualizações: a verificação aparece antes do chat. Se houver novidade, uma tela mostra a versão, as mudanças e as opções Atualizar agora e Depois. O download tem progresso real e só começa com confirmação; Depois não autoriza instalação na próxima abertura. Durante o uso, o app também verifica periodicamente. Configurações e atalhos são mantidos, com rollback se a nova versão não iniciar. Veja UPDATES.md para o fluxo completo e publicação via Wrangler. Código aberto: https://github.com/sethziin/lumachat. Não há serviço ou tarefa agendada instalada.

Os cabeçalhos usam apenas luma e o gato branco. As duas janelas usam cantos com alfa por pixel e antialiasing, sem moldura nativa. O modo só chat não desenha contorno ao redor da janela.

Licenças em THIRD-PARTY.md e LICENCAS.txt.

O Luma mantém uma única instância por sessão do Windows. Abrir outra cópia restaura a janela existente da bandeja, sem criar outro ícone ou conexão.

## Organização local

O projeto ativo fica em `D:\Projetos\LumaChat`. Código e recursos permanecem na raiz e nas pastas `fonts`, `icons`, `vendor`, `site`, `tools` e `tests`. Arquivos gerados ficam em `build/`. Cada pacote validado fica em `dist/<versão>/`, com EXE, fonte, manifesto e `validation/`. A pasta de entrega contém somente `LumaChat.exe`; o GitHub Releases guarda as versões públicas. Preferências ficam em `%LOCALAPPDATA%\LumaChat` e a instalação em `%LOCALAPPDATA%\Programs\Luma`.
