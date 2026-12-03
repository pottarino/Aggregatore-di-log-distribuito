#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define COORD_IP    "127.0.0.1"
#define COORD_PORT  8080
#define N_MESSAGGI  10
#define PAUSA_SEC   3

typedef struct {
    uint32_t uid;
    int32_t  dato;
} MESSAGE;

static int connetti(uint16_t porta) {
    int sd = socket(AF_INET, SOCK_STREAM, 0);
    if (sd == -1) { perror("socket"); exit(1); }
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(porta);
    inet_pton(AF_INET, COORD_IP, &addr.sin_addr);
    if (connect(sd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("connect"); exit(1);
    }
    return sd;
}

static void invia(int sd, uint32_t uid, int32_t dato) {
    MESSAGE msg;
    msg.uid       = htonl(uid);
    msg.dato      = (int32_t) htonl((uint32_t) dato);
    if (write(sd, &msg, sizeof(msg)) != sizeof(msg)) perror("write");
}

/* Connessione lunga con pause: usarlo per mandare SIGINT al coordinatore
   mentre questo produttore e' ancora connesso, e verificare che il
   coordinatore smetta di accettare nuove connessioni ma attenda che
   questo figlio finisca di scrivere prima di terminare.
   L'UID inviato e' il PID di questo processo. */
/* Porta del coordinatore passabile come primo argomento (default COORD_PORT). */
int main(int argc, char *argv[]) {
    uint16_t porta = (argc > 1) ? (uint16_t) atoi(argv[1]) : COORD_PORT;
    uint32_t uid = (uint32_t) getpid();
    int sd = connetti(porta);
    printf("[lento] connesso, uid=%u, invio %d messaggi con pausa di %ds: usalo per testare SIGINT sul coordinatore mentre sono ancora connesso\n",
           uid, N_MESSAGGI, PAUSA_SEC);
    for (int i = 0; i < N_MESSAGGI; i++) {
        invia(sd, uid, i);
        printf("[lento] inviato dato=%d\n", i);
        sleep(PAUSA_SEC);
    }
    close(sd);
    printf("[lento] connessione chiusa\n");
    return 0;
}
