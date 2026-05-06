# SIP VoIP UDP Demo

Projeto didatico em C para demonstrar uma troca simplificada de mensagens SIP sobre UDP entre um cliente e um servidor.

Autor: Igor Ferreira

## Objetivo

Executar os programas `sip_cliente` e `sip_servidor`, observar as mensagens SIP exibidas no terminal e identificar o fluxo de sinalizacao usado para registro, estabelecimento e encerramento de uma chamada VoIP.

## Fluxo implementado

1. `OPTIONS`: o cliente verifica as capacidades do servidor.
2. `REGISTER`: o cliente registra o usuario `alice` no servidor SIP.
3. `INVITE`: o cliente solicita uma chamada para `bob`.
4. `100 Trying`: o servidor informa que esta processando a chamada.
5. `180 Ringing`: o servidor simula o destino chamando.
6. `200 OK`: o servidor aceita a chamada e retorna uma descricao SDP.
7. `ACK`: o cliente confirma o recebimento do `200 OK`.
8. `BYE`: o cliente encerra a chamada.
9. `200 OK`: o servidor confirma o encerramento.

## Estrutura

```text
sip-voip-udp-demo/
├── src/
│   ├── sip_cliente.c
│   ├── sip_servidor.c
│   └── sip_common.h
├── scripts/
│   ├── build_windows.ps1
│   └── build_linux.sh
├── docs/
│   ├── relatorio-telefonia-ip-sip-igor-ferreira.pdf
│   ├── execucao.md
│   ├── explicacao.md
│   └── sequencia-sip.md
├── Makefile
├── .gitignore
└── README.md
```

## Compilacao no Windows

No PowerShell, dentro da pasta do projeto:

```powershell
.\scripts\build_windows.ps1
```

Ou manualmente:

```powershell
gcc -o sip_servidor.exe src/sip_servidor.c -Wall -Wextra -std=c11 -lws2_32
gcc -o sip_cliente.exe src/sip_cliente.c -Wall -Wextra -std=c11 -lws2_32
```

## Compilacao no Linux ou macOS

```bash
chmod +x scripts/build_linux.sh
./scripts/build_linux.sh
```

Ou usando Make:

```bash
make
```

## Execucao

Abra dois terminais na raiz do projeto.

Terminal 1:

```bash
./sip_servidor
```

No Windows:

```powershell
.\sip_servidor.exe
```

Terminal 2:

```bash
./sip_cliente 127.0.0.1
```

No Windows:

```powershell
.\sip_cliente.exe 127.0.0.1
```