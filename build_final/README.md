# Simulador de Pipeline MIPS

Projeto desenvolvido para a disciplina de **Arquitetura de Computadores** do curso de **Licenciatura em Computação**.

## Autores
- Artur Garcia
- Felipe Vieira Saliba Rebouças
- João Pedro Vargas

> **Observação:** O projeto também foi publicado no GitHub e podemos disponibilizar o link do repositório caso seja necessário.

## Como compilar e executar

Compile os arquivos-fonte com um compilador C (como o `gcc`):

```bash
gcc main.c parser.c simulador.c -o simulador
```

Execute passando o caminho de um arquivo Assembly (`.asm`) como argumento (ou informe-o quando solicitado no terminal):

```bash
./simulador exemplo.asm
```

Ao final da execução, o relatório completo da simulação é exibido no terminal e salvo em `relatorio_simulacao.txt`.
