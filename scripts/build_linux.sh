#!/usr/bin/env bash
set -e

echo "Compilando servidor SIP..."
gcc -o sip_servidor src/sip_servidor.c -Wall -Wextra -std=c11

echo "Compilando cliente SIP..."
gcc -o sip_cliente src/sip_cliente.c -Wall -Wextra -std=c11

echo "Build finalizado."
echo "Execute em um terminal: ./sip_servidor"
echo "Execute em outro terminal: ./sip_cliente 127.0.0.1"
