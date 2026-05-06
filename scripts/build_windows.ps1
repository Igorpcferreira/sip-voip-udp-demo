Write-Host "Compilando servidor SIP..."
gcc -o sip_servidor.exe src/sip_servidor.c -Wall -Wextra -std=c11 -lws2_32

Write-Host "Compilando cliente SIP..."
gcc -o sip_cliente.exe src/sip_cliente.c -Wall -Wextra -std=c11 -lws2_32

Write-Host "Build finalizado."
Write-Host "Execute em um terminal: .\sip_servidor.exe"
Write-Host "Execute em outro terminal: .\sip_cliente.exe 127.0.0.1"
