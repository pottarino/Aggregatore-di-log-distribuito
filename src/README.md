# Sistemi Operativi 2 - Homework 2
#### Realizzato da Andrea Scodanibbio ([showmae](https://github.com/showmae) su GitHub) e Francesco Signori ([pottarino](https://github.com/pottarino) su GitHub)

---

## Sintassi

```bash
./aggregatore PORTA_SERVER
./produttore [NUMERO_MESSAGGI] [ATTESA] [PORTA]
./produttore_* [PORTA_SERVER]
```

---

## Descrizione

### AGGREGATORE
`aggregatore` è un programma che funge da server, in ascolto sulla porta `PORTA_SERVER` data in input, sull’IP `127.0.0.1`, in attesa di ricevere messaggi da parte di un numero arbitrariamente grande di produttori, in contemporanea. I messaggi vengono scritti sul file di log `"log.txt"` il quale viene periodicamente archiviato qualora superi una dimensione prefissata.

### PRODUTTORE
`produttore` è un programma che funge da client, il quale si connette a un server all’IP `127.0.0.1` sulla porta `PORTA`, mandando un numero `NUMERO_MESSAGGI` di messaggi (contenenti il numero `UID` e un dato numerico, che va da `1` a `NUMERO_MESSAGGI` incluso), i quali vengono mandati a intervalli regolari di `ATTESA` secondi.

### PRODUTTORE_*
`produttore_*` è una famiglia di programmi che ha il compito di predisporre alcune configurazioni di produttore già create, con porta default `8080` ma assegnabile tramite input; di seguito il dettaglio:

| NOME | NUMERO MESSAGGI | ATTESA | PORTA |
| :--- | :---: | :---: | :---: |
| `produttore_base` | 5 | 1 | 8080 |
| `produttore_lento` | 10 | 3 | 8080 |
| `produttore_veloce` | 100000 | ~0 | 8080 |
| `produttore_fantasma` | 0 | INDEFINITA | 8080 |

---

## Panoramica

### AGGREGATORE
`aggregatore` è un Aggregatore di Log Distribuito, al quale vengono inviati dei dati provenienti da molteplici sorgenti, producendo un file di log.

I dati hanno la forma di un “Messaggio”, definito secondo una precisa formattazione descritta più avanti. Ogni messaggio contiene un `UID` e un dato numerico.

Quando l’aggregatore riceve un messaggio, vengono registrati i due attributi inviati, oltre all’istante temporale corrente. In seguito, viene richiesto al sistema operativo un lock sul file `log.txt`. Una volta ottenuto, si procede con la scrittura di una riga nel log, in modalità append, che segue il formato `[TIMESTAMP, UID, DATO]`, per poi rilasciare il lock sul file, permettendo la scrittura ad eventuali concorrenti (o, perché no, al processo stesso in un ciclo successivo).

---

## Formato Messaggi

Il formato dei messaggi, condiviso da `aggregatore` e `produttore` (così come tutti i `produttore_*`) è il seguente:

```c
typedef struct {
    uint32_t uid;
    int32_t  dato;
} MESSAGE;
```

Pertanto, un aggregatore può sostenere un numero totale di $2^{32} - 1$ `UID` diversi, e può ricevere dati numerici interi in $[-2^{31}, 2^{31} - 1]$.
Nello specifico, il valore di `UID` dovrebbe corrispondere al PID del processo.

> **ATTENZIONE:**
> L’`UID` `0` è riservato come valore speciale per le connessioni che non inviano alcun messaggio, di cui però si vuole tracciare il passaggio. Pertanto, questi produttori fantasma lasciano il segno della propria connessione in `[TIMESTAMP, 0, “DISCONNECT”]` (vedere esempio `produttore_fantasma`).

---

## Esempi

```bash
./aggregatore 12345
```
Attiva l’aggregatore sulla porta `12345`.

```bash
./produttore 10 1 12345
```
Crea un produttore che invia alla socket in ascolto sulla porta `12345` `10` messaggi, ad intervalli regolari di un secondo, con `UID` pari al PID.

---

## Gestione dei Segnali

La gestione dei segnali riguarda esclusivamente `aggregatore`.

* **SIGPIPE**
  Quando un produttore si disconnette, viene generato il segnale `SIGPIPE`, che viene gestito dal coordinatore scrivendo sul file di log `[TIMESTAMP, UID, “DISCONNECT”]`.

* **SIGINT**
  Quando il coordinatore riceve il segnale `SIGINT`, questo porta a una terminazione del programma: il coordinatore non accetta più nessuna richiesta di alcun tipo, e attende che tutti i figli finiscano di scrivere. Una volta terminata la scrittura da parte di tutti i figli, il coordinatore termina naturalmente.

* **SIGALRM**
  Il coordinatore sfrutta `SIGALRM` al fine di controllare che il file di log non abbia superato la dimensione di `2000000` byte, eseguendo un controllo ogni `2` secondi. Qualora questa condizione sia vera, archivia il file di log rinominandolo in `<TIMESTAMP>_log.txt`, permettendo ai figli di continuare indisturbati, creando quando e se necessario un nuovo `log.txt`.

---

## Casi di Test

> **ATTENZIONE:** i seguenti casi di test sono indicativi e gli `UID` non rappresentano i PID dei vari processi.

### Esecuzione sequenziale

Lanciando i seguenti comandi:
```bash
./aggregatore 8080 &
./produttore_base
```

Alla fine del processo creato da `produttore_base`, verrà creato e scritto un `log.txt`, con il seguente contenuto (qualora questo non sia già inizializzato):

```text
[29/08/2026 - 18:45:07, 1001, 0]
[29/08/2026 - 18:45:08, 1001, 1]
[29/08/2026 - 18:45:09, 1001, 2]
[29/08/2026 - 18:45:10, 1001, 3]
[29/08/2026 - 18:45:11, 1001, 4]
[20260829_184512, 1001, DISCONNECT]
```

Lanciando poco dopo il seguente comando:
```bash
./produttore_lento
```

Alla fine del processo `produttore_lento`, il log conterrà ora il seguente testo:

```text
[29/08/2026 - 18:45:07, 1001, 0]
[29/08/2026 - 18:45:08, 1001, 1]
[29/08/2026 - 18:45:09, 1001, 2]
[29/08/2026 - 18:45:10, 1001, 3]
[29/08/2026 - 18:45:11, 1001, 4]
[20260829_184512, 1001, DISCONNECT]
[29/08/2026 - 18:50:09, 5000, 0]
[29/08/2026 - 18:50:12, 5000, 1]
[29/08/2026 - 18:50:15, 5000, 2]
[29/08/2026 - 18:50:18, 5000, 3]
[29/08/2026 - 18:50:21, 5000, 4]
[29/08/2026 - 18:50:24, 5000, 5]
[29/08/2026 - 18:50:27, 5000, 6]
[29/08/2026 - 18:50:30, 5000, 7]
[29/08/2026 - 18:50:33, 5000, 8]
[29/08/2026 - 18:50:36, 5000, 9]
[20260829_185039, 5000, DISCONNECT]
```

### Esecuzione concorrente

Ripulendo il log, è possibile anche apprezzare come il programma preveda l’accesso concorrente al file di log, lanciando quasi contemporaneamente i seguenti comandi:
```bash
./produttore_lento &
./produttore_base &
```

Al termine dei due processi, questo è il contenuto di `log.txt`:

```text
[29/08/2026 - 18:53:37, 5000, 0] → produttore lento
[29/08/2026 - 18:53:39, 1001, 0] → produttore base
[29/08/2026 - 18:53:40, 5000, 1]
[29/08/2026 - 18:53:40, 1001, 1]
[29/08/2026 - 18:53:41, 1001, 2]
[29/08/2026 - 18:53:42, 1001, 3]
[29/08/2026 - 18:53:43, 5000, 2]
[29/08/2026 - 18:53:43, 1001, 4]
[20260829_185344, 1001, DISCONNECT]
[29/08/2026 - 18:53:46, 5000, 3]
[29/08/2026 - 18:53:49, 5000, 4]
[29/08/2026 - 18:53:52, 5000, 5]
[29/08/2026 - 18:53:55, 5000, 6]
[29/08/2026 - 18:53:58, 5000, 7]
[29/08/2026 - 18:54:01, 5000, 8]
[29/08/2026 - 18:54:04, 5000, 9]
[20260829_185407, 5000, DISCONNECT]
```