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

#define N_MESSAGGI_DEFAULT   100
#define ATTESA_DEFAULT       0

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

static void usage(const char *prog) {
    fprintf(stderr,
        "Sintassi: %s [NUMERO_MESSAGGI] [ATTESA] [PORTA]\n"
        "  NUMERO_MESSAGGI  quanti messaggi inviare (default %d)\n"
        "  ATTESA           secondi di pausa tra un invio e il successivo (default %d)\n"
        "  PORTA            porta del coordinatore a cui connettersi (default %d)\n"
        "  L'UID inviato e' il PID di questo processo, non e' un parametro.\n",
        prog, N_MESSAGGI_DEFAULT, ATTESA_DEFAULT, COORD_PORT);
}

/* Produttore generico e parametrizzabile: invia i numeri da 1 a NUMERO_MESSAGGI,
   con una pausa di ATTESA secondi tra un invio e il successivo. L'UID inviato
   e' sempre il PID del processo (cosi' da essere un identificativo autentico).
   Uso: ./produttore [NUMERO_MESSAGGI] [ATTESA] [PORTA]
   Default: NUMERO_MESSAGGI=100, ATTESA=0, PORTA=COORD_PORT */
int main(int argc, char *argv[]) {
    if (argc == 1) {
        usage(argv[0]);
        exit(1);
    }

    uint32_t uid             = (uint32_t) getpid();
    int      numero_messaggi = (argc > 1) ? atoi(argv[1]) : N_MESSAGGI_DEFAULT;
    int      attesa          = (argc > 2) ? atoi(argv[2]) : ATTESA_DEFAULT;
    uint16_t porta            = (argc > 3) ? (uint16_t) atoi(argv[3]) : COORD_PORT;

    int sd = connetti(porta);
    printf("[generico] connesso, uid=%u, invio %d messaggi (1..%d) con attesa=%ds\n",
           uid, numero_messaggi, numero_messaggi, attesa);

    for (int i = 1; i <= numero_messaggi; i++) {
        invia(sd, uid, i);
        printf("[generico] inviato dato=%d\n", i);
        if (attesa > 0) sleep(attesa);
    }

    close(sd);
    printf("[generico] connessione chiusa\n");
    return 0;
}
