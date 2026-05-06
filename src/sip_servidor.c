#include "sip_common.h"

#define MAX_REGISTRATIONS 10

typedef struct {
    char uri[128];
    char ip[64];
    int port;
} SipRegistration;

static SipRegistration registrations[MAX_REGISTRATIONS];
static int registration_count = 0;

static void send_response(socket_t sock, const struct sockaddr_in *client, const char *response) {
    printf("\n[Servidor -> Cliente]\n%s\n", response);
    if (sendto(sock, response, (int)strlen(response), 0, (const struct sockaddr *)client, sizeof(*client)) == SOCKET_ERROR) {
        print_socket_error("sendto");
    }
}

static void handle_options(socket_t sock, const struct sockaddr_in *client, const char *message) {
    char via[512] = "SIP/2.0/UDP 127.0.0.1:5070";
    char from[512] = "<sip:unknown@localhost>";
    char call_id[256] = "unknown";
    char cseq[128] = "1 OPTIONS";
    char response[BUF_SIZE];

    extract_header_value(message, "Via:", via, sizeof(via));
    extract_header_value(message, "From:", from, sizeof(from));
    extract_header_value(message, "Call-ID:", call_id, sizeof(call_id));
    extract_header_value(message, "CSeq:", cseq, sizeof(cseq));

    printf("[OPTIONS] Consulta de capacidades recebida.\n");

    snprintf(response, sizeof(response),
        "SIP/2.0 200 OK\r\n"
        "Via: %s\r\n"
        "From: %s\r\n"
        "To: <sip:server@127.0.0.1>\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %s\r\n"
        "Allow: INVITE, ACK, BYE, CANCEL, REGISTER, OPTIONS\r\n"
        "Accept: application/sdp\r\n"
        "Content-Length: 0\r\n\r\n",
        via, from, call_id, cseq);

    send_response(sock, client, response);
}

static void handle_register(socket_t sock, const struct sockaddr_in *client, const char *message) {
    char via[512] = "SIP/2.0/UDP 127.0.0.1:5070";
    char from[512] = "<sip:unknown@localhost>";
    char call_id[256] = "unknown";
    char cseq[128] = "1 REGISTER";
    char contact[512] = "<sip:unknown@127.0.0.1:5070>";
    char response[BUF_SIZE];
    char client_ip[64];

    extract_header_value(message, "Via:", via, sizeof(via));
    extract_header_value(message, "From:", from, sizeof(from));
    extract_header_value(message, "Call-ID:", call_id, sizeof(call_id));
    extract_header_value(message, "CSeq:", cseq, sizeof(cseq));
    extract_header_value(message, "Contact:", contact, sizeof(contact));

    inet_ntop(AF_INET, &client->sin_addr, client_ip, sizeof(client_ip));

    if (registration_count < MAX_REGISTRATIONS) {
        strncpy(registrations[registration_count].uri, from, sizeof(registrations[registration_count].uri) - 1);
        registrations[registration_count].uri[sizeof(registrations[registration_count].uri) - 1] = '\0';
        snprintf(registrations[registration_count].ip, sizeof(registrations[registration_count].ip), "%s", client_ip);
        registrations[registration_count].port = ntohs(client->sin_port);
        registration_count++;
    }

    printf("[REGISTER] Usuario registrado: %s via %s:%d\n", from, client_ip, ntohs(client->sin_port));

    snprintf(response, sizeof(response),
        "SIP/2.0 200 OK\r\n"
        "Via: %s\r\n"
        "From: %s\r\n"
        "To: %s\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %s\r\n"
        "Contact: %s\r\n"
        "Expires: 3600\r\n"
        "Content-Length: 0\r\n\r\n",
        via, from, from, call_id, cseq, contact);

    send_response(sock, client, response);
}

static void send_invite_response(socket_t sock, const struct sockaddr_in *client, const char *status_line, const char *via, const char *from, const char *to, const char *call_id, const char *cseq, const char *body) {
    char response[BUF_SIZE];
    if (body && strlen(body) > 0) {
        snprintf(response, sizeof(response),
            "SIP/2.0 %s\r\n"
            "Via: %s\r\n"
            "From: %s\r\n"
            "To: %s;tag=server123\r\n"
            "Call-ID: %s\r\n"
            "CSeq: %s\r\n"
            "Contact: <sip:server@127.0.0.1:%d>\r\n"
            "Content-Type: application/sdp\r\n"
            "Content-Length: %zu\r\n\r\n"
            "%s",
            status_line, via, from, to, call_id, cseq, SIP_PORT, strlen(body), body);
    } else {
        snprintf(response, sizeof(response),
            "SIP/2.0 %s\r\n"
            "Via: %s\r\n"
            "From: %s\r\n"
            "To: %s;tag=server123\r\n"
            "Call-ID: %s\r\n"
            "CSeq: %s\r\n"
            "Content-Length: 0\r\n\r\n",
            status_line, via, from, to, call_id, cseq);
    }
    send_response(sock, client, response);
}

static void handle_invite(socket_t sock, const struct sockaddr_in *client, const char *message) {
    char via[512] = "SIP/2.0/UDP 127.0.0.1:5070";
    char from[512] = "<sip:alice@127.0.0.1>";
    char to[512] = "<sip:bob@127.0.0.1>";
    char call_id[256] = "unknown";
    char cseq[128] = "1 INVITE";

    const char *sdp_body =
        "v=0\r\n"
        "o=servidor 1 1 IN IP4 127.0.0.1\r\n"
        "s=Sessao SIP Didatica\r\n"
        "c=IN IP4 127.0.0.1\r\n"
        "t=0 0\r\n"
        "m=audio 5004 RTP/AVP 0\r\n"
        "a=rtpmap:0 PCMU/8000\r\n";

    extract_header_value(message, "Via:", via, sizeof(via));
    extract_header_value(message, "From:", from, sizeof(from));
    extract_header_value(message, "To:", to, sizeof(to));
    extract_header_value(message, "Call-ID:", call_id, sizeof(call_id));
    extract_header_value(message, "CSeq:", cseq, sizeof(cseq));

    printf("[INVITE] Inicio de chamada recebido.\n");

    send_invite_response(sock, client, "100 Trying", via, from, to, call_id, cseq, NULL);
    send_invite_response(sock, client, "180 Ringing", via, from, to, call_id, cseq, NULL);
    send_invite_response(sock, client, "200 OK", via, from, to, call_id, cseq, sdp_body);
}

static void handle_ack(const char *message) {
    char call_id[256] = "unknown";
    extract_header_value(message, "Call-ID:", call_id, sizeof(call_id));
    printf("[ACK] Confirmacao recebida para Call-ID %s. A sessao RTP poderia iniciar neste ponto.\n", call_id);
}

static void handle_bye(socket_t sock, const struct sockaddr_in *client, const char *message) {
    char via[512] = "SIP/2.0/UDP 127.0.0.1:5070";
    char from[512] = "<sip:alice@127.0.0.1>";
    char to[512] = "<sip:bob@127.0.0.1>";
    char call_id[256] = "unknown";
    char cseq[128] = "1 BYE";
    char response[BUF_SIZE];

    extract_header_value(message, "Via:", via, sizeof(via));
    extract_header_value(message, "From:", from, sizeof(from));
    extract_header_value(message, "To:", to, sizeof(to));
    extract_header_value(message, "Call-ID:", call_id, sizeof(call_id));
    extract_header_value(message, "CSeq:", cseq, sizeof(cseq));

    printf("[BYE] Encerramento de chamada recebido.\n");

    snprintf(response, sizeof(response),
        "SIP/2.0 200 OK\r\n"
        "Via: %s\r\n"
        "From: %s\r\n"
        "To: %s\r\n"
        "Call-ID: %s\r\n"
        "CSeq: %s\r\n"
        "Content-Length: 0\r\n\r\n",
        via, from, to, call_id, cseq);

    send_response(sock, client, response);
}

static void process_message(socket_t sock, const struct sockaddr_in *client, const char *message) {
    if (strncmp(message, "OPTIONS", 7) == 0) {
        handle_options(sock, client, message);
    } else if (strncmp(message, "REGISTER", 8) == 0) {
        handle_register(sock, client, message);
    } else if (strncmp(message, "INVITE", 6) == 0) {
        handle_invite(sock, client, message);
    } else if (strncmp(message, "ACK", 3) == 0) {
        handle_ack(message);
    } else if (strncmp(message, "BYE", 3) == 0) {
        handle_bye(sock, client, message);
    } else {
        printf("[AVISO] Metodo SIP nao reconhecido.\n");
    }
}

int main(void) {
    if (sip_startup() != 0) {
        return 1;
    }

    socket_t sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == INVALID_SOCKET) {
        print_socket_error("socket");
        sip_cleanup();
        return 1;
    }

    struct sockaddr_in server;
    memset(&server, 0, sizeof(server));
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(SIP_PORT);

    if (bind(sock, (struct sockaddr *)&server, sizeof(server)) == SOCKET_ERROR) {
        print_socket_error("bind");
        CLOSE_SOCKET(sock);
        sip_cleanup();
        return 1;
    }

    printf("============================================================\n");
    printf("Servidor SIP UDP ouvindo na porta %d\n", SIP_PORT);
    printf("Pressione Ctrl+C para encerrar.\n");
    printf("============================================================\n");

    while (1) {
        char buffer[BUF_SIZE];
        struct sockaddr_in client;
        socklen_t client_size = sizeof(client);
        memset(buffer, 0, sizeof(buffer));
        memset(&client, 0, sizeof(client));

        int bytes = recvfrom(sock, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&client, &client_size);
        if (bytes == SOCKET_ERROR) {
            print_socket_error("recvfrom");
            continue;
        }

        buffer[bytes] = '\0';
        char client_ip[64];
        inet_ntop(AF_INET, &client.sin_addr, client_ip, sizeof(client_ip));

        printf("\n[Cliente -> Servidor] origem=%s:%d\n%s\n", client_ip, ntohs(client.sin_port), buffer);
        process_message(sock, &client, buffer);
    }

    CLOSE_SOCKET(sock);
    sip_cleanup();
    return 0;
}
