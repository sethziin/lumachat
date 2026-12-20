# Alterações

## 3.4.6

- Canal e espectadores em blocos com o mesmo fundo das mensagens.
- Ícone de olho nativo do Windows e contador apenas numérico.
- Primeira consulta de espectadores começa imediatamente ao conectar ou trocar de canal.
- Pacotes organizados por versão, com uma única cópia de entrega e relatórios separados.

## 3.4.5

- Faixa exclusiva no topo do modo só chat para canal e viewers.
- Mensagens começam abaixo dessa faixa, sem sobrepor nem encobrir a contagem.

## 3.4.4

- Correção na aquisição e exibição do número real de espectadores; não usamos as tags IRC de mensagens para inferir a contagem.
- Atualização verificada para ambos os cabeçalhos e para o canal TheAquarelly.


- Contagem de viewers obtida do total público da transmissão, com atualização periódica.
- Cabeçalhos normal e só chat mostram o número junto ao canal conectado.
- Contagem é removida ao mudar de canal ou quando a transmissão fica offline.

## 3.4.3

- O cabeçalho do modo só chat mostra a contagem atual de viewers.
- A contagem também aparece no painel principal e some enquanto a conexão está indisponível.

## 3.4.2

- Apenas uma instância do Luma pode ficar aberta por sessão do Windows, mesmo usando cópias em pastas diferentes.
- Abrir novamente restaura o app existente da bandeja e recupera a interface.
- A proteção aguarda a saída do app durante atualizações e é liberada automaticamente se o processo encerrar.

## 3.4.1

- Removida a moldura DWM que aparecia ao redor do chat transparente.
- Restaurados os cantos suaves por alfa por pixel no app principal.
- Aplicados os mesmos cantos suaves à janela de atualização, sem recorte serrilhado.

## 3.4.0

- Tela de atualização com novidades e confirmação antes de instalar.
- Barra de progresso com porcentagem real do download.
- Verificação de atualização antes da abertura do chat.
- Escolher Depois permite continuar usando o app sem instalar.
- Cantos nativos do Windows nas janelas opacas e cabeçalhos unificados em luma.
- Preferências e atalhos preservados, com recuperação da versão anterior em caso de falha.

## 3.3.0

- Botão Prévia antes de ativar a sobreposição transparente.
- Prévia com fundo, seta de retorno e confirmação Ativar só chat.
- Aviso de pausa movido para o cabeçalho, sem cobrir mensagens.
- Testada migração real pelo atualizador original da 3.2.0, com rollback e preferências preservadas.

## 3.2.0

- Atualizador automático com distribuição por Cloudflare/Wrangler.
- Manifestos assinados e verificação nativa CNG; instalação na próxima abertura.
- Backup, verificação de inicialização e rollback automático.
- Configurações e atalhos preservados e testados durante atualização e rollback.
- Verificação manual pelo menu da bandeja ou Configurações → Ações.
- Código aberto no GitHub sob Apache-2.0, sem chaves privadas ou dados de usuário.

## 3.1.0

- Adicionado ícone permanente na área de notificação do Windows, com gato branco.
- Clique no ícone restaura a interface e recupera a interação com o mouse.
- Menu da bandeja: restaurar, só chat, configurações, ocultar e sair.
- Fechar e minimizar recolhem o aplicativo; Sair encerra e remove o ícone.
- Recriação do ícone quando o Explorer reinicia, com nova tentativa se o shell estiver indisponível.
- Removida a seta oculta no canto da sobreposição. Atalhos continuam disponíveis.
- Centralizado o versionamento em version.h, com política SemVer documentada.

## 3.0.2

- Corrigido fundo duplicado em mensagens com mais de uma linha.
- Cliques nas mensagens deixaram de expandir a interface.

## 3.0.1

- Corrigidos ícones da janela e abertura centralizada.
- Adicionados botões individuais para editar atalhos.
