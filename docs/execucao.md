# Execucao dos programas

## 1. Compilar

Windows:

```powershell
.\scripts\build_windows.ps1
```

Linux ou macOS:

```bash
chmod +x scripts/build_linux.sh
./scripts/build_linux.sh
```

## 2. Iniciar o servidor

```powershell
.\sip_servidor.exe
```

O servidor fica ouvindo mensagens UDP na porta SIP 5060.

## 3. Iniciar o cliente

```powershell
.\sip_cliente.exe 127.0.0.1
```

O cliente envia as mensagens SIP para o servidor local.

## 4. Evidencias esperadas no terminal

No cliente, devem aparecer as mensagens:

- `OPTIONS`
- `REGISTER`
- `INVITE`
- `ACK`
- `BYE`

No servidor, devem aparecer as mensagens recebidas e as respostas:

- `200 OK` para `OPTIONS`
- `200 OK` para `REGISTER`
- `100 Trying`, `180 Ringing` e `200 OK` para `INVITE`
- `200 OK` para `BYE`
