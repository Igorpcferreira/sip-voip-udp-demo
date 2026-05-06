#include "sip_common.h"

typedef struct {
    socket_t sock;
    struct sockaddr_in server;
    char server_ip[64];
    char local_ip[64];
    char user[64];
    char call_id[128];
    int cseq;
} SipClient;

static void generate_call_id(char *out, size_t out_size) {
    unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)GET_PID();
    srand(seed);
    snprintf(out, out_size, "%08x-%04x@cliente", (unsigned int)time(NULL), rand() & 0xFFFF);
}

static int send_message(SipClient *client, const char *message) {
    printf("\n[Cliente -> Servidor]\n%s", message);
    int result = sendto(client->sock, message, (int)strlen(message), 0, (const struct sockaddr *)&client->server, sizeof(client->server));
    if (result == SOCKET_ERROR) {
        print_socket_error("sendto");
        return -1;
    }
    return 0;
}

static int wait_response(SipClient *client, char *buffer, size_t buffer_size) {
    struct sockaddr_in origin;
    socklen_t origin_size = sizeof(origin);
    memset(buffer, 0, buffer_size);

    int bytes = recvfrom(client->sock, buffer, (int)buffer_size - 1, 0, (struct sockaddr *)&origin, &origin_size);
    if (bytes == SOCKET_ERROR) {
        printf("[TIMEOUT] Nenhuma resposta recebida em %d segundos.\n", TIMEOUT_SECONDS);
        return -1;
    }

    buffer[bytes] = '\0';
    printf("\n[Servidor -> Cliente]\n%s\n", buffer);
    return extract_status_code(buffer);
}

static int init_client(SipClient *client, const char *server_ip, const char *user) {
    struct sockaddr_in local;

    memset(client, 0, sizeof(*client));
    snprintf(client->server_ip, sizeof(client->server_ip), "%s", server_ip);
    snprintf(client->user, sizeof(client->user), "%s", user);
    get_localhost_ip(client->local_ip, sizeof(client->local_ip));
    generate_call_id(client->call_id, sizeof(client->call_id));
    client->cseq = 1;

    client->sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (client->sock == INVALID_SOCKET) {
        print_socket_error("socket");
        return -1;
    }

    configure_receive_timeout(client->sock, TIMEOUT_SECONDS);

    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = INADDR_ANY;
    local.sin_port = htons(CLIENT_PORT);

    if (bind(client->sock, (struct sockaddr *)&local, sizeof(local)) == SOCKET_ERROR) {
        print_socket_error("bind");
        CLOSE_SOCKET(client->sock);
        return -1;
    }

    memset(&client->server, 0, sizeof(client->server));
    client->server.sin_family = AF_INET;
    client->server.sin_port = htons(SIP_PORT);
    if (inet_pton(AF_INET, server_ip, &client->server.sin_addr) != 1) {
        fprintf(stderr, "Endereco de servidor invalido: %s\n", server_ip);
        CLOSE_SOCKET(client->sock);
        return -1;
    }

    return 0;
}

static int send_options(SipClient *client) {
    char message[BUF_SIZE];
    snprintf(message, sizeof(message),
        "OPTIONS sip:%s SIP/2.0\r\n"
        "Via: SIP/2.0/UDP %s:%d;branch=z9hG4bK-options-%d\r\n"
        "From: <sip:%s@%s>;tag=client-options\r\n"
        "To: <sip:server@%s>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %d OPTIONS\r\n"
        "Accept: application/sdp\r\n"
        "Content-Length: 0\r\n\r\n",
        client->server_ip, client->local_ip, CLIENT_PORT, rand(), client->user, client->server_ip,
        client->server_ip, client->call_id, client->cseq++);
    return send_message(client, message);
}

static int send_register(SipClient *client) {
    char message[BUF_SIZE];
    snprintf(message, sizeof(message),
        "REGISTER sip:%s SIP/2.0\r\n"
        "Via: SIP/2.0/UDP %s:%d;branch=z9hG4bK-register-%d\r\n"
        "From: <sip:%s@%s>;tag=client-register\r\n"
        "To: <sip:%s@%s>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %d REGISTER\r\n"
        "Contact: <sip:%s@%s:%d>\r\n"
        "Expires: 3600\r\n"
        "Content-Length: 0\r\n\r\n",
        client->server_ip, client->local_ip, CLIENT_PORT, rand(), client->user, client->server_ip,
        client->user, client->server_ip, client->call_id, client->cseq++, client->user,
        client->local_ip, CLIENT_PORT);
    return send_message(client, message);
}

static int send_invite(SipClient *client, const char *destination) {
    char message[BUF_SIZE];
    const char *sdp_body =
        "v=0\r\n"
        "o=alice 1 1 IN IP4 127.0.0.1\r\n"
        "s=Chamada SIP\r\n"
        "c=IN IP4 127.0.0.1\r\n"
        "t=0 0\r\n"
        "m=audio 5004 RTP/AVP 0 8\r\n"
        "a=rtpmap:0 PCMU/8000\r\n"
        "a=rtpmap:8 PCMA/8000\r\n";

    generate_call_id(client->call_id, sizeof(client->call_id));

    snprintf(message, sizeof(message),
        "INVITE sip:%s@%s SIP/2.0\r\n"
        "Via: SIP/2.0/UDP %s:%d;branch=z9hG4bK-invite-%d\r\n"
        "From: <sip:%s@%s>;tag=client-invite\r\n"
        "To: <sip:%s@%s>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %d INVITE\r\n"
        "Contact: <sip:%s@%s:%d>\r\n"
        "Content-Type: application/sdp\r\n"
        "Content-Length: %zu\r\n\r\n"
        "%s",
        destination, client->server_ip, client->local_ip, CLIENT_PORT, rand(), client->user,
        client->server_ip, destination, client->server_ip, client->call_id, client->cseq++,
        client->user, client->local_ip, CLIENT_PORT, strlen(sdp_body), sdp_body);
    return send_message(client, message);
}

static int send_ack(SipClient *client, const char *destination) {
    char message[BUF_SIZE];
    snprintf(message, sizeof(message),
        "ACK sip:%s@%s SIP/2.0\r\n"
        "Via: SIP/2.0/UDP %s:%d;branch=z9hG4bK-ack-%d\r\n"
        "From: <sip:%s@%s>;tag=client-invite\r\n"
        "To: <sip:%s@%s>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %d ACK\r\n"
        "Content-Length: 0\r\n\r\n",
        destination, client->server_ip, client->local_ip, CLIENT_PORT, rand(), client->user,
        client->server_ip, destination, client->server_ip, client->call_id, client->cseq++);
    return send_message(client, message);
}

static int send_bye(SipClient *client, const char *destination) {
    char message[BUF_SIZE];
    snprintf(message, sizeof(message),
        "BYE sip:%s@%s SIP/2.0\r\n"
        "Via: SIP/2.0/UDP %s:%d;branch=z9hG4bK-bye-%d\r\n"
        "From: <sip:%s@%s>;tag=client-invite\r\n"
        "To: <sip:%s@%s>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %d BYE\r\n"
        "Content-Length: 0\r\n\r\n",
        destination, client->server_ip, client->local_ip, CLIENT_PORT, rand(), client->user,
        client->server_ip, destination, client->server_ip, client->call_id, client->cseq++);
    return send_message(client, message);
}

int main(int argc, char *argv[]) {
    const char *server_ip = argc > 1 ? argv[1] : "127.0.0.1";
    char buffer[BUF_SIZE];
    int status;
    SipClient client;

    if (sip_startup() != 0) {
        return 1;
    }

    if (init_client(&client, server_ip, "alice") != 0) {
        sip_cleanup();
        return 1;
    }

    printf("============================================================\n");
    printf("Cliente SIP UDP: alice@%s\n", server_ip);
    printf("Servidor destino: %s:%d\n", server_ip, SIP_PORT);
    printf("Porta local do cliente: %d\n", CLIENT_PORT);
    printf("============================================================\n");

    separator("PASSO 1 - OPTIONS");
    send_options(&client);
    status = wait_response(&client, buffer, sizeof(buffer));
    printf("Status OPTIONS: %d\n", status);

    sleep_seconds(1);

    separator("PASSO 2 - REGISTER");
    send_register(&client);
    status = wait_response(&client, buffer, sizeof(buffer));
    printf("Status REGISTER: %d\n", status);

    sleep_seconds(1);

    separator("PASSO 3 - INVITE");
    send_invite(&client, "bob");

    status = wait_response(&client, buffer, sizeof(buffer));
    printf("Resposta provisional: %d\n", status);

    status = wait_response(&client, buffer, sizeof(buffer));
    printf("Resposta provisional: %d\n", status);

    status = wait_response(&client, buffer, sizeof(buffer));
    printf("Resposta final: %d\n", status);

    if (status == 200) {
        separator("PASSO 4 - ACK");
        send_ack(&client, "bob");
        printf("ACK enviado. A sessao RTP poderia iniciar apos esta confirmacao.\n");

        printf("\nSimulando chamada ativa por 3 segundos.\n");
        sleep_seconds(3);

        separator("PASSO 5 - BYE");
        send_bye(&client, "bob");
        status = wait_response(&client, buffer, sizeof(buffer));
        printf("Status BYE: %d\n", status);
    }

    CLOSE_SOCKET(client.sock);
    sip_cleanup();
    printf("\nFim da demonstracao SIP.\n");
    return 0;
}
