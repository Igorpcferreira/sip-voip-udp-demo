# Diagrama de sequencia SIP

```text
Cliente SIP                       Servidor SIP
    |                                  |
    | OPTIONS                          |
    |--------------------------------->|
    | 200 OK                           |
    |<---------------------------------|
    |                                  |
    | REGISTER                         |
    |--------------------------------->|
    | 200 OK                           |
    |<---------------------------------|
    |                                  |
    | INVITE                           |
    |--------------------------------->|
    | 100 Trying                       |
    |<---------------------------------|
    | 180 Ringing                      |
    |<---------------------------------|
    | 200 OK + SDP                     |
    |<---------------------------------|
    | ACK                              |
    |--------------------------------->|
    |                                  |
    | Sessao RTP poderia iniciar        |
    |                                  |
    | BYE                              |
    |--------------------------------->|
    | 200 OK                           |
    |<---------------------------------|
```

## Resumo das mensagens

| Mensagem | Direcao | Finalidade |
|---|---|---|
| OPTIONS | Cliente para servidor | Verificar capacidades do servidor SIP |
| 200 OK | Servidor para cliente | Confirmar que o servidor esta disponivel |
| REGISTER | Cliente para servidor | Registrar o usuario no servidor |
| 200 OK | Servidor para cliente | Confirmar o registro |
| INVITE | Cliente para servidor | Solicitar inicio de chamada |
| 100 Trying | Servidor para cliente | Informar que a requisicao esta sendo processada |
| 180 Ringing | Servidor para cliente | Simular toque no destino |
| 200 OK + SDP | Servidor para cliente | Aceitar a chamada e informar parametros de midia |
| ACK | Cliente para servidor | Confirmar o aceite da chamada |
| BYE | Cliente para servidor | Encerrar a chamada |
| 200 OK | Servidor para cliente | Confirmar encerramento |
```
