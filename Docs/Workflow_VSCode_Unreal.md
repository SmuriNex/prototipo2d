# Workflow VS Code + Unreal

O workspace deve ser aberto na raiz do repositório. O projeto Unreal reconhecível pelo editor está em `MeuProjeto/MeuProjeto.uproject`.

## Ciclo de trabalho

```mermaid
flowchart LR
    A[Alterar uma etapa pequena] --> B[Revisar diagnósticos]
    B --> C[Compilar com Unreal Build Tool]
    C --> D[Executar testes relevantes]
    D --> E[Filtrar logs por categoria]
    E --> F[Revisar git diff]
    F --> A
```

- A compilação real do Unreal e o Unreal Header Tool são a fonte de verdade para C++ refletido.
- Um aviso isolado do IntelliSense não justifica alterar macros Unreal válidas.
- Alterações em `UCLASS`, `USTRUCT`, `UENUM`, `UPROPERTY` ou `UFUNCTION` podem exigir compilação completa e reinicialização do Editor; Live Coding não cobre todos esses casos.
- `Saved` continua visível no Explorer para facilitar a leitura de logs e capturas, mas fica fora da busca e do monitoramento de arquivos.
- `Binaries`, `DerivedDataCache`, `Intermediate` e `.vs` ficam ocultos somente no Explorer; nada é removido do disco.

## Extensões e integração

As recomendações ficam em `.vscode/extensions.json`. Boreal pode detectar o `.uproject`, a Engine e os comandos de build/launch, mas não é uma dependência do código nem dos testes. Caso a extensão não detecte a instalação local, use o fluxo Unreal já configurado na máquina.

Não há `tasks.json` ou `launch.json`: a localização da Unreal Engine varia entre máquinas e uma configuração sem caminho resolvível não seria portável.

## JSON data-driven

Os dados de gameplay ficam em `MeuProjeto/Content/Data`. Mantenha os arquivos formatados e valide a sintaxe antes de revisar sua estrutura no JSON Crack:

```powershell
Get-ChildItem MeuProjeto/Content/Data -Recurse -Filter *.json |
  ForEach-Object {
    Get-Content -LiteralPath $_.FullName -Raw -Encoding UTF8 |
      ConvertFrom-Json | Out-Null
  }
```

Validadores e testes do próprio projeto continuam necessários para detectar IDs duplicados, referências ou efeitos inválidos; a validação acima cobre apenas a sintaxe JSON.

## Revisão humana

- Use GitLens para revisar autoria e diffs, mantendo cada mudança restrita ao seu escopo.
- Use Unreal Log Analyzer com as categorias específicas do projeto; evite depender de `LogTemp` em código novo.
- Image Preview e Luna Paint servem para inspeção de assets bitmap legados ou auxiliares. A representação atual é `PrototypePrimitive3D`; a produção final seguirá a Art Bible quando ela for fechada na Fase 9.
- Markdown Preview Enhanced renderiza os diagramas Mermaid desta documentação.
