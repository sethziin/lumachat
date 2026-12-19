# Atualizações automáticas

Distribuição: https://lumachat-updates.lpn688c.workers.dev/
Fonte aberto: https://github.com/sethziin/lumachat

## Para quem usa

Baixe a versão 3.2.0 ou posterior uma vez e abra o EXE normalmente. Versões anteriores não contêm o atualizador e não conseguem se atualizar sozinhas para esta primeira versão.

A partir de 3.4.0, a verificação aparece primeiro, antes da janela de chat. Se não houver versão mais nova, o chat abre normalmente. Se houver, uma tela mostra as novidades assinadas e pergunta se deseja atualizar agora ou depois.

Atualizar agora inicia o download, mostra porcentagem e bytes recebidos, verifica o arquivo e reinicia para instalar. Depois abre ou mantém o chat funcionando, sem instalar. Se adiar durante um download, o arquivo pode terminar de baixar, mas a instalação continua dependendo de confirmação. Um download já pronto não é instalado automaticamente ao abrir novamente.

O app continua verificando a cada seis horas enquanto estiver aberto. Verificar atualizações, em Configurações → Ações ou na bandeja, abre a mesma tela manualmente. Falha na verificação inicial não bloqueia o uso do chat; a versão atual é mantida.

As versões 3.2/3.3 ainda usam seu mecanismo anterior para migrar uma primeira vez para 3.4. Depois que esta versão está instalada, o novo fluxo de confirmação passa a valer. Versões anteriores à 3.2 precisam receber um EXE com atualizador uma vez.

As preferências continuam em `%LOCALAPPDATA%\LumaChat\settings.ini`. O atualizador troca apenas o executável, preservando o caminho original para manter atalhos do Windows. Ele não apaga configurações nem redefine as combinações de teclas. A pasta precisa permitir gravação pelo seu usuário; não coloque o EXE em um diretório protegido que exija administração.

## Integridade e recuperação

O manifesto é assinado com ECDSA P-256/SHA-256 e verificado pela API CNG do Windows, usando uma chave pública incorporada. O executável precisa coincidir com tamanho, SHA-256 e versão assinados, além de ser um PE x64. A conexão usa HTTPS com certificado validado e não segue redirecionamentos de download.

Um processo auxiliar temporário, extraído do próprio EXE, espera o app fechar e usa ReplaceFileW com backup. A nova versão sinaliza que inicializou a janela; se isso não acontecer, o auxiliar tenta restaurar o EXE anterior. Uma versão que falhou fica bloqueada localmente; uma versão posterior poderá ser instalada. Se a pasta estiver bloqueada, a atualização é adiada e a versão atual é mantida. Antivírus ou restrições do Windows podem impedir gravações; o app não altera essas proteções.

Estado e downloads ficam em `%LOCALAPPDATA%\LumaChat\updates`, separados do INI. O teste usa `updates-test` e `settings-test.ini`. Nenhuma preferência, canal, atalho ou credencial é enviada ao servidor de atualização. O servidor recebe apenas requisições normais de arquivo por HTTPS.

## Para publicar uma versão

1. Altere os três componentes em version.h conforme VERSIONING.md e atualize CHANGELOG.md.
2. Use Windows x64 com Build Tools C++, Windows SDK, Python 3, PowerShell 7 e Node/npm. Essas ferramentas são apenas para desenvolvimento; o usuário final usa um único EXE.
3. Execute `tools/publish.ps1`. Ele compila, testa emotes/interface e atualização/rollback, empacota, gera e assina o manifesto e usa Wrangler para publicar os assets na Cloudflare. O Wrangler deve estar autenticado na conta proprietária do Worker. O deploy é feito somente depois dos testes.
4. Faça commit/tag da versão revisada no GitHub. O repositório contém o código aberto sob Apache-2.0; o Worker serve os binários e o manifesto. Não envie chaves privadas ao GitHub.

O cabeçalho update_public_key.h contém apenas a chave pública e deve acompanhar o código. A chave privada de publicação está protegida por DPAPI em `%LOCALAPPDATA%\LumaChatPublisher\signing-key.dpapi`, fora do projeto. Ela depende do perfil Windows do publicador: preserve o perfil/chave com seu backup seguro. Não rode Initialize para substituir uma chave perdida em um canal existente; clientes instalados confiam na chave pública original. Rotacionar essa chave exige uma migração de confiança planejada.

Assets versionados em site/public/releases não devem ser alterados ou removidos enquanto puderem estar em uso. Eles não são commitados; preserve-os no ambiente de publicação. O arquivo estável site/public/stable/update.json é trocado a cada publicação. O manifesto público não contém a chave privada.

Os testes cobrem arquivo alterado, assinatura inválida, versão malformada, host errado, tamanho excessivo, versão do EXE diferente, instalação bem-sucedida, falha de inicialização, rollback e preservação de todos os campos de preferência/atalhos usados na regressão. Não equivalem a testar todos os antivírus ou configurações de Windows existentes.
