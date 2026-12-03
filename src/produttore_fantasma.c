#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define COORD_IP    "127.0.0.1"
#define COORD_PORT  8080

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

/* Si connette e chiude subito senza inviare nemmeno un messaggio completo.
   Caso limite: id_processo lato coordinatore resta al valore di default (0)
   perche' read_message fallisce al primo giro, quindi ci si aspetta una riga
   "[TIMESTAMP, 0, DISCONNECT]" nel log. Verifica che il child non crashi e
   non si blocchi in attesa di byte che non arriveranno mai. */
int main(int argc, char *argv[]) {
    uint16_t porta = (argc > 1) ? (uint16_t) atoi(argv[1]) : COORD_PORT;
    int sd = connetti(porta);
    printf("[fantasma] connesso, chiudo subito senza inviare nulla\n");
    close(sd);
    printf("[fantasma] connessione chiusa\n");
    return 0;
}
