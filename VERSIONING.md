# Versionamento

O projeto usa MAJOR.MINOR.PATCH, seguindo SemVer como política de compatibilidade do aplicativo. Para este produto, os contratos estáveis são o formato das preferências, seus atalhos persistidos e os comandos documentados. Mudanças na interface que preservam esses contratos não justificam, sozinhas, aumentar MAJOR.

- **MAJOR:** quebra de compatibilidade desses contratos, como remover comandos suportados ou exigir uma mudança de preferências sem migração compatível. Reinicia MINOR e PATCH.
- **MINOR:** recurso novo compatível, como a bandeja nesta versão. Reinicia PATCH. Por isso 3.0.2 passa a **3.1.0**.
- **PATCH:** correção compatível de comportamento incorreto. Uma correção posterior de 3.1.0 será 3.1.1.
- **Pré-lançamento:** `-alpha.1`, `-beta.1`, `-rc.1` indicam versões antes da estável; não são correções publicadas. Esta entrega é estável, sem sufixo.
- **Metadados de build:** `+identificador` identificam a compilação, sem alterar a precedência SemVer. Não substituem o incremento necessário para publicar uma mudança.

`version.h` é a única fonte numérica: LUMA_VERSION_MAJOR, LUMA_VERSION_MINOR e LUMA_VERSION_PATCH. App, tooltip da bandeja, diagnóstico, User-Agent, recursos do EXE e CMake usam essa fonte. O recurso numérico do Windows é MAJOR,MINOR,PATCH,0; o quarto campo é a revisão de arquivo, mantida em zero nesta política, e não faz parte do SemVer de três números.

Uma versão publicada não muda de conteúdo. O empacotador usa nomes versionados e recusa sobrescrever um EXE publicado com conteúdo diferente. As cópias de conveniência sem versão, como LumaChat-source.zip, apontam para a entrega mais recente; não são identificadores imutáveis.

Os números 2.x/3.0 já distribuídos ficam preservados como histórico. O projeto adota esta regra formal a partir de 3.1.0; não renomeia versões antigas retroativamente.

Referência: https://semver.org/lang/pt-BR/
