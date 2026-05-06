# Explicacao resumida

O projeto simula uma sinalizacao SIP simplificada entre um cliente e um servidor usando UDP. O cliente representa o usuario `alice` e o servidor atua como um servidor SIP didatico, recebendo requisicoes, interpretando o metodo SIP e retornando respostas apropriadas.

Primeiro, o cliente envia `OPTIONS` para verificar se o servidor esta ativo e quais metodos ele aceita. Em seguida, envia `REGISTER` para registrar o usuario no servidor. Depois, envia `INVITE` para iniciar uma chamada para `bob`. O servidor responde com `100 Trying`, indicando que a chamada esta sendo processada, depois com `180 Ringing`, simulando o toque no destino, e finalmente com `200 OK`, informando que a chamada foi aceita. O cliente confirma com `ACK`. Apos uma pequena simulacao de chamada ativa, o cliente envia `BYE` e o servidor responde com `200 OK`, encerrando a sessao.

As mensagens exibidas no terminal permitem visualizar a estrutura textual do SIP, incluindo campos como `Via`, `From`, `To`, `Call-ID`, `CSeq`, `Contact`, `Content-Type` e `Content-Length`. O corpo SDP presente no `INVITE` e no `200 OK` descreve parametros de midia, como porta RTP e codecs de audio.
