# C Best Practices and Info

- oggetto che ritorna una `struct`
    - Struct piccola/moderata e semplice da copiare → ritorna la struct per valore (e tale valore cessa di esistere fuori dallo scope di funzione del chiamante)
    - Oggetto grande, condiviso, modificabile da più parti o allocato dinamicamente → ritorna un puntatore
    - Mai ritornare il puntatore a una variabile locale (una variabiel che "vive" solo all'interno di una funzione)

- Accesso e assegnamento ai campi di una `struct`
    - `operation.type` accede al campo `type` della struct `operation`, come `oggetto.proprieta` in JavaScript. In C i campi e i loro tipi sono fissati dalla definizione della struct.
    - `operation.type == END_OPERATIONS` confronta il campo con la costante dell'enum; `operation.type = END_OPERATIONS;` assegna quel valore al campo.
    - Si usa `.` con la struct e `->` con un puntatore alla struct: `ptr->type = END_OPERATIONS;`.
    - Anche l'inizializzazione ricorda un object literal JavaScript: in C si chiama **inizializzazione designata** (`.campo = valore`).

    ```c
    graph_operation operation = {.type = END_OPERATIONS}; // inizializza la struct
    operation.type = ADD_EDGE;                           // modifica solo type
    operation = (graph_operation){.type = END_OPERATIONS}; // assegna l'intera struct
    ```

    Nell'ultima riga `(graph_operation){...}` è un **compound literal**. Negli esempi con `{.type = ...}`, gli altri campi interi (`u`, `v`, `weight`) vengono impostati a zero.

- **Inizializzazione designata di `locked_component_ids`**. I nomi `.u` e `.v` indicano quale campo riceve ciascun valore.

    ```c
    locked_component_ids locked_components = {.u = 0, .v = 0};
    ```

    La forma abbreviata `{0}` dà lo stesso risultato. Mette lo `0` esplicito nel primo campo (`u`) e il C inizializza il campo omesso (`v`) a `0`. In `consumer.c`, quando i nodi sono validi, `locker_lock(...)` restituisce la struct con gli ID effettivi e l'assegnamento successivo la copia in `locked_components`.

- **Struct annidate per valore**: un campo come `circular_buffer queue;` incorpora la struct interna nella memoria della struct esterna. Quando crei un `bounded_buffer`, esiste anche la sua `queue`, con la stessa durata e senza un'allocazione separata.

    ```c
    bounded_buffer buffer;           // esiste anche buffer.queue
    bounded_buffer_init(&buffer, 64); // inizializza il buffer e alloca i dati della coda
    ```

    Esistere non significa essere inizializzata: la dichiarazione locale senza inizializzatore lascia i campi indeterminati e non chiama automaticamente funzioni di inizializzazione. Inoltre, i puntatori interni come `queue.data` non allocano da soli la memoria puntata.

    Con `circular_buffer *queue;`, invece, il campo contiene solo un puntatore: devi farlo puntare a una struct valida. Anche con una struct incorporata puoi passarne l'indirizzo (`&buffer.queue`) a una funzione che riceve `circular_buffer *`.

- struttura dati `union`
    ```c
    union Dato {
        int i;
        float f;
        char c;
    };
    ```
    Con una union i campi i, f e c occupano la stessa memoria.
    La union avrà dimensione sufficiente a contenere il campo più grande (più eventuale padding).

- usa `assert` per precondizioni, postcondizioni e invarianti interne che segnalano errori di programmazione; valida gli input con controlli normali

- i nomi delle variabili e delle funzioni sono in formato `snake_case`

- le struct si mettono nel file .h

- non è necessario creare una cartella models contente le struct: si mettono direttamente nel modulo

- Una funzione che ritorna una `struct` non può ritornare `NULL`; questo è un valore per puntatori, non per una `struct`.

- L’utilizzo degli apici singoli anziché doppi in `fprintf` genera una costante multicarattere di tipo `int` anziché una stringa; tale valore viene interpretato come un indirizzo di memoria, il cui accesso può causare un segmentation fault.

- In printf, %f è corretto sia per float sia per double, perché gli argomenti di tipo float vengono automaticamente promossi a double.

- Nella funzione di cancellazione, se l'arco (u,v) appartiene alla MSF, viene prima rimosso da gHash e da vicini. Poi Lu e Lv si costruiscono con due visite in ampiezza (BFS) successive, una da u e una da v, che seguono solo gli archi con msf == true. Poiché l'arco è già stato tolto, nessuna visita può attraversarlo, quindi ciascuna raggiunge esattamente i nodi del proprio sottoalbero.

```c 
int hash_edge(const arco *edge, int hash_table_length)
```
`const` Per dire che la funzione non deve modificare l’arco puntato da edge.

- `char *[]` è equivalente a `char **`

- `int` numero intero con segno `size_t` intero senza segno

- `exit(EXIT_FAILURE)` termina l'intero programma da qualunque funzione venga chiamato, `return EXIT_FAILURE` termina il main
e restituisce l'errore al sistema operativo

- aggiunta di librerie esterne: #include "tomlc17.h" serve solo a rendere visibili dichiarazioni, tipi e funzioni. Non compila automaticamente l’implementazione. Occorre quindi compilare la libreria

- il compilatore trova la libreria tomlc17 senza importare il percorso esatto perchè il Makefile imposta questa opzione nel compilatore `INCLUDES = -I lib/tomlc17` che va a cercare gli header in `lib/tomlc17/`

- `*config = (Config){0};` azzera tutti i campi della struct config (passata come parametro)

- Le include guard servono ad evitare che un certo modulo (un file header) venga incluso più volte nello stesso file compilato:
```c
    #ifndef <MODULE_NAME>_H
    #define <MODULE_NAME>_H

    /* dichiarazioni */

    #endif
```

- `enum` serve a rappresentare un insieme finito di valori simbolici leggibili; tutti i valori possibili sono identificati da costanti simboliche intere
    ```c
    enum Giorno {
        LUNEDI,
        MARTEDI,
        MERCOLEDI,
        GIOVEDI,
        VENERDI
    };
    ```

- per accedere ai campi di una struct si usa `->` quando si ha un puntatore a una struct, mentre si usa il `.` quando nella variabile c'è la struct stessa. `config_ptr->operator_name` equivale a `(*config_ptr).operator_name`

- `struct` vs `typedef struct`: `struct <nome_tipo>` definisce la struct, mentre `typedef struct <nome_tipo>` crea anche un alias per usarla senza scrivere `struct`.

- il tipo `atomic_bool` è usato per supportare le operazioni `atomic_load()` e `atomic_store()`. Questo operazioni sono atomiche, ovvero indivisibili rispetto agli altri thread: nessun thread può osservare una scrittura parziale. `atomic_bool` garantisce che le operazioni di lettura e scrittura su tale variabile siano atomiche e sicure tra tutti i thread senza l'uso di lock

- `volatile` indica al compilatore che gli accessi a una variabile hanno effetti osservabili: il valore può cambiare anche per cause esterne al normale flusso del codice. Il compilatore non deve eliminare le letture o sostituirle con un valore conservato da una lettura precedente. Si usa, per esempio, con registri hardware e semplici flag modificati da un signal handler.

    ```c
    #include <signal.h>

    volatile sig_atomic_t continua = 1;
    ```

    Negli esempi del professore, l'handler può assegnare `continua = 0` e il codice principale può rileggere il flag per decidere quando fermarsi. `sig_atomic_t` è il tipo adatto a questo semplice scambio con l'handler; `volatile` da solo non rende atomiche le operazioni e non sincronizza i thread. Anche `x++` rimane una lettura seguita da un aggiornamento: per dati condivisi fra thread servono mutex oppure tipi atomici con un protocollo corretto.

- dichiarare una variabile o una funzione con `static` significa che quella variabile è visibile solo nel file .c in cui è dichiarata (internal linkage)

- Principali tipi

    | Tipo                 | Descrizione                        | Dimensione tipica  |  Esempio                             |
    | -------------------- | ---------------------------------- | -----------------: |  ----------------------------------- |
    | `char`               | carattere / intero piccolo         |             1 byte | `char c = 'A';   `                     |
    | `signed char`        | intero con segno                   |             1 byte | `signed char x =     -10;`              |
    | `unsigned char`      | intero senza segno                 |             1 byte | `unsigned char x     = 255;`            |
    | `short`              | intero corto                       |             2 byte | `short x = -1000;    `                  |
    | `unsigned short`     | intero corto senza segno           |             2 byte | `unsigned short  x = 1000;`          |
    | `int`                | intero standard                    |             4 byte | `int x = -42;    `                      |
    | `unsigned int`       | intero senza segno                 |             4 byte | `unsigned int x  = 42U;`             |
    | `long`               | intero lungo                       |         4 o 8 byte | `long x =    100000L;`                 |
    | `unsigned long`      | intero lungo senza segno           |         4 o 8 byte | `unsigned long x     = 100000UL;`       |
    | `long long`          | intero molto lungo                 |             8 byte | `long long x =   100000LL;`           |
    | `unsigned long long` | intero molto lungo senza segno     |             8 byte | `unsigned long   long x = 100000ULL;` |
    | `float`              | virgola mobile, precisione singola |             4 byte | `float x = 3.14f;    `                  |
    | `double`             | virgola mobile, precisione doppia  |             8 byte | `double x = 3.14;    `                  |
    | `long double`        | virgola mobile estesa              |    8, 12 o 16 byte | `long double x =     3.14L;`            |
    | `_Bool` / `bool`     | valore booleano                    |      1 byte tipico | `bool ok = true; `                   |
    | `void`               | assenza di valore                  |                  — | `void funzione   (void);`              |

- Un `void *` è un puntatore generico a un oggetto: conserva l'indirizzo, ma non specifica il tipo del contenuto. Per leggere il valore devi prima convertirlo nel tipo di puntatore corretto, così il compilatore sa quanti byte leggere e come interpretarli.

    ```c
    int numero = 42;
    void *p = &numero;
    // int valore = *p;        // non valido: il tipo puntato è void
    int valore = *(int *)p;    // legge 42 come int
    ```

    La conversione non trasforma i dati: devi sapere che l'oggetto puntato è davvero del tipo indicato. Nel `circular_buffer`, `data` è un `void *` perché `memcpy` copia i byte senza interpretarli; `element_size` indica quanti byte copiare per elemento.

- specificatori
    | Specificatore | Significato | Esempio |
    |---|---|---|
    | `%d` / `%i` | intero con segno | `printf("%d", 42);` |
    | `%u` | intero senza segno | `printf("%u", 42u);` |
    | `%f` | numero floating-point | `printf("%f", 3.14);` |
    | `%e` / `%E` | notazione scientifica | `printf("%e", 3.14);` |
    | `%g` / `%G` | formato compatto tra `%f` e `%e` | `printf("%g", 3.14);` |
    | `%c` | singolo carattere | `printf("%c", 'A');` |
    | `%s` | stringa | `printf("%s", "ciao");` |
    | `%x` / `%X` | intero in esadecimale | `printf("%x", 255);` |
    | `%o` | intero in ottale | `printf("%o", 8);` |
    | `%p` | indirizzo/puntatore | `printf("%p", ptr);` |
    | `%%` | stampa il carattere `%` | `printf("50%%");` |

    In `printf`, `%d` e `%i` sono equivalenti: stampano un `int` con segno in decimale.

    Nota: con `printf`, un `float` viene promosso a `double`, quindi si usa `%f`.

- **`fscanf`: lettura formattata da file** (`<stdio.h>`). Legge dal punto corrente del file, avanza nella lettura e scrive i valori nelle variabili indicate tramite i loro indirizzi:

    ```c
    int u, v, w;
    int letti = fscanf(file, "%d %d %d", &u, &v, &w);
    // Usa tutti e tre i valori solo se letti == 3.
    ```

    `file` è un `FILE *` già aperto; il formato descrive cosa leggere. `&u` passa l'indirizzo dove scrivere il valore. Anche `&operation->u` è l'indirizzo di un campo della struct. Il tipo deve corrispondere al formato: `%d` richiede `int *`, `%c` richiede `char *`, `%f` richiede `float *` e `%lf` richiede `double *`.

    **Valore restituito:** il numero di assegnamenti riusciti, non il numero di caratteri letti. Nell'esempio può essere `3`, `2`, `1` o `0`; `0` indica che il formato non corrisponde all'input prima di assegnare un valore. Restituisce `EOF` se incontra fine file o un errore di lettura prima della prima conversione. Se aveva già assegnato dei valori, restituisce il loro numero. `feof(file)` e `ferror(file)` permettono di distinguere fine file ed errore di lettura.

    **Spazi e newline:** `%d` salta automaticamente gli spazi iniziali, mentre `%c` legge anche spazi e newline. Uno spazio nel formato salta una sequenza di spazi, tab e newline, anche vuota. Per leggere il prossimo carattere non bianco, nel progetto usiamo:

    ```c
    char tipo;
    while (fscanf(file, " %c", &tipo) == 1) {
        // Gestisci il carattere letto.
    }
    ```

    I caratteri letterali devono corrispondere all'input: `" sp %d %d"` richiede il testo `sp` seguito da due interi; `sp` non conta nel valore restituito. `fscanf` può attraversare le newline e non verifica da sola il formato di un'intera riga: per elaborare rigorosamente una riga alla volta si può usare `fgets` seguito da `sscanf`. Se una lettura fallisce per formato errato, il carattere non corrispondente può restare nel file: ripetere la stessa lettura senza avanzare può bloccare il ciclo.


- codici del manuale `man` di Linux e delle librerie installate. Il manuale documenta Linux e le librerie presenti sul sistema, non il linguaggio C in astratto.

    | Sezione | Contenuto                            | Esempio                     |
    | ------- | ------------------------------------ | --------------------------- |
    | `1`     | comandi utente                       | `man 1 gcc`                 |
    | `2`     | chiamate di sistema del kernel       | `man 2 open`                |
    | `3`     | funzioni di libreria C               | `man 3 printf`              |
    | `4`     | dispositivi e file speciali          | `man 4 null`                |
    | `5`     | formati di file e configurazioni     | `man 5 passwd`              |
    | `6`     | giochi                               | `man 6`                     |
    | `7`     | panoramiche, protocolli, convenzioni | `man 7 pthreads`            |
    | `8`     | comandi amministrativi               | `man 8 mount`               |
    | `9`     | funzioni interne del kernel          | soprattutto sviluppo kernel |


- scrivere `struct <struct-name>` consiste nel creare una struttura con tag struct-name. il nome completo è quindi: `struct timespec`. Per poter scrivere solo `timespec <identifier>` serve un alias con typedef: `typedef struct timespec timespec`

- `0.0f` è il valore zero ma indica esplicitamente che si tratta di un `float`

- `GammaDoseRateResult get_gamma_dose_rate(void)` la keyword `void` usata parametro nella segnatura di una funzione (file header .h) sta ad indicare che questa fuznione non riceve argomenti

- Su Linux il comando `apropos <topic>` permette di fare una ricerca per topic delle pagine presenti nel manuale Linux `man`

- fine grained: distingue variazioni molto piccole

- quando si fa riferimento a un campo dentro ad una struct, la segnalazione di `<unnamed>` significa semplicemente che la struct è anonima

    <img src="./images/unnamed-struct.png" width="600">

- `typedef` crea un nome alternativo per un tipo. Esempio:
    ```c
    typedef unsigned int uint;
    ```

- il valore restituito da una funzione eseguita dal `pthread_create` può essere recuperato con `pthread_join()` 

- L'unica firma compatibile della funzione che viene data in pasto a `pthread_create` è 
    ```c
    void *<function_name>(void *args);
    ```
    ovvero una funzione che ritorna un `void *` e riceve un solo parametro `void *` (oovero un puntatore qualunque)

- la funzione passata a `pthread_create` può essere successivamente interpretato come puntatore ad un altro tipo, viene fatto un cast
    ```c
    GammaDoseRateWorkerParams *params = args;
    ```

- le funzioni static devono stare solo nel file .c e non nel .h. Di fatto static rende "privata" la funzione, ovvero visibile solo dentro ad un certo file.

- Eccezione: evento anomalo o errore che interrompe il normale flusso delle istruzioni

- C non ha eccezioni, quindi la gestione degli errori è soprattutto una combinazione di segnalazione, propagazione e decisione su cosa fare dopo

- Per leggere una struct senza copiarla, usa un puntatore a `const`: `void debug_print_edge(const arco *edge);`. Il compilatore impedisce modifiche alla struct tramite `edge`.

- `const` si usa anche per parametri per valore: in `void f(const int n)`, il compilatore impedisce di modificare la copia locale di `n`. Serve a evitare modifiche accidentali interne; il parametro resta passato per valore.

- l’aritmetica dei puntatori è definita in unità di elementi del tipo puntato. Ad esempio
    ```c
    int *p;
    p + 1
    ```
    avanza di un totale di byte dato da:

    ```c
    sizeof(int)
    ```
- l'aritmetica dei puntatori permette di calcolare l'indirizzo dell'elemento desiderato a partire dall'indirizzo iniziale e dal suo indice. Ad esempio con questo codice si ottiere l'indirizzo del terzo `int` della lista:
    ```c
    int *base;
    base + 2;
    ```
- Il tipo del puntatore non cambia la memoria: cambia la lunghezza dei passi con cui la attraversi.

- Un puntatore è un robottino sulla memoria: l’indirizzo dice da dove parte, il tipo decide quanto sono lunghi i suoi passi.

## NULL e puntatori nulli

- `NULL` è una macro definita dagli header standard, per esempio `<stddef.h>`. Nel C11 usato dal progetto rappresenta una **costante di puntatore nullo**: può essere definita, per esempio, come `0` oppure `((void *)0)`. Non è una variabile e non è un tipo.

- Il tipo dell'espressione `NULL` dipende dalla definizione della macro. Quando viene assegnata a un puntatore, viene convertita nel valore nullo di quel tipo:

    ```c
    int *p = NULL;  // p è un puntatore a int, con valore nullo
    ```

- Un **puntatore nullo** non punta a nessun oggetto o funzione. Si usa per indicare un riferimento assente, la fine di una lista o un risultato non trovato, secondo il significato stabilito dal codice.

- `p == NULL` controlla se il puntatore è nullo. Se lo è, non puoi accedere a memoria tramite `*p` o `p->campo`: sarebbe comportamento indefinito, spesso un segmentation fault.

- Scrivere `p = NULL` non alloca e non libera memoria. Il valore nullo è garantito dal linguaggio, ma la sua rappresentazione in memoria non deve necessariamente essere composta da tutti bit a zero.

- In una funzione del thread che restituisce `void *`, `return NULL;` restituisce un puntatore nullo come risultato: qui significa **nessun risultato da consegnare al chiamante**. È il `return` a terminare il thread, non il valore `NULL`.

    ```c
    if (operation.type == END_OPERATIONS)
        return NULL;
    ```

- Nell'esempio, `END_OPERATIONS` è il messaggio estratto dalla coda che indica la fine del lavoro; `NULL` è invece il risultato restituito dal thread. Il main può recuperarne il valore con `pthread_join`; con `pthread_join(thread, NULL)` sceglie di non recuperarlo.

## Inizializzazione dei mutex

- Con gli attributi predefiniti, puoi inizializzare un mutex alla dichiarazione:

    ```c
    pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
    ```

    Oppure dichiararlo e inizializzarlo tramite funzione:

    ```c
    pthread_mutex_t lock;
    xpthread_mutex_init(&lock, NULL, __LINE__, __FILE__);
    ```

    Entrambe le forme producono un mutex inizialmente sbloccato con gli attributi predefiniti. La macro non esegue controlli sugli errori; la funzione restituisce un esito, controllato dal wrapper `xpthread_mutex_init`. La funzione permette inoltre di specificare attributi personalizzati al posto di `NULL`.

- **Scegli una sola forma**: chiamare `pthread_mutex_init` su un mutex già inizializzato, anche tramite `PTHREAD_MUTEX_INITIALIZER`, ha comportamento indefinito.

- In entrambi i casi, quando il mutex è sbloccato e nessun thread può più usarlo, puoi distruggerlo con `xpthread_mutex_destroy(&lock, __LINE__, __FILE__)`.

## pthread_attr_t: attributi del thread

- `pthread_attr_t` è il tipo che contiene le impostazioni con cui creare un thread, per esempio la dimensione dello stack e la modalità **joinable** oppure **detached**.
- In `pthread_create`, `thread` è il puntatore dove viene scritto l'identificatore del nuovo thread (`pthread_t`); `attr` è invece il puntatore alle impostazioni da usare.
- Passare `NULL` come secondo argomento usa le impostazioni predefinite. Il thread è **joinable**, quindi puoi aspettarne la terminazione con `pthread_join`: è la scelta usata nel progetto.
- Per impostazioni personalizzate, dichiari `pthread_attr_t attr`, la inizializzi con `pthread_attr_init(&attr)`, la configuri tramite le funzioni `pthread_attr_set...` e passi `&attr`. La sola dichiarazione non basta: gli attributi vanno inizializzati.
- Dopo la creazione puoi chiamare `pthread_attr_destroy(&attr)` per liberare le risorse degli attributi: questo non termina il thread. Un thread **detached** rilascia automaticamente le proprie risorse interne quando termina e non può essere aspettato con `pthread_join`.

## pthread_join e terminazione dei consumatori

- **Avviare i consumatori prima del ciclo di produzione**: nel progetto il produttore è il main. Se crea i consumatori solo dopo aver accodato tutte le operazioni, con un buffer da 64 posti si blocca al 65° inserimento: aspetta spazio libero, ma nessun consumatore esiste ancora per liberarlo. Il main non può quindi raggiungere il codice che li crea.

- **Principio del blocco e filosofi a cena**: il progresso dipende da un'azione che l'attesa stessa impedisce. Qui il main aspetta un'estrazione, che richiede consumatori, la cui creazione richiede che il main prosegua. Nei filosofi a cena, se ciascuno prende la forchetta sinistra e aspetta la destra senza lasciare la prima, tutti aspettano una risorsa trattenuta dal vicino: si forma un'attesa circolare e nessuno può avanzare. Nel buffer, invece, `pthread_cond_wait` rilascia il mutex: il blocco dipende dai consumatori non ancora creati, non da un mutex trattenuto durante l'attesa.

- `pthread_join` non uccide il thread e non gli invia segnali: aspetta soltanto che termini. Nel progetto il consumatore estrae `END_OPERATIONS` e termina con `return NULL;`; a quel punto la `join` può completarsi. `END_OPERATIONS` è un messaggio nella coda, non un segnale del sistema operativo.

- `pthread_create` avvia un thread; `pthread_join` aspetta che quel thread termini. La `join` blocca soltanto il chiamante: nel progetto è il main ad aspettare, mentre gli altri consumatori possono continuare a lavorare. Se il thread è già terminato, l'attesa non serve e la chiamata può completarsi subito.

- In `xpthread_join(consumers[i], NULL, __LINE__, __FILE__)`, `consumers[i]` identifica il thread da aspettare. `NULL` indica che non interessa recuperarne il risultato. `__LINE__` e `__FILE__` servono al nostro wrapper per indicare dove è avvenuto un eventuale errore.

- Non fare la `join` dopo ogni normale `enqueue_operation`: un consumatore non termina dopo una singola operazione, ma continua a estrarre fino a `END_OPERATIONS`. Il main rimarrebbe bloccato ad aspettarlo senza poter produrre le operazioni successive e inviare il segnale di fine.

- Anche i due cicli di invio dei terminatori e di `join` devono restare separati. Un `END_OPERATIONS` può essere estratto da **qualunque consumatore**, non necessariamente da `consumers[i]`. Se invii un solo terminatore e aspetti subito `consumers[0]`, potrebbe prenderlo `consumers[1]`: il primo rimarrebbe in attesa e il main non potrebbe più inviare gli altri terminatori.

- L'ordine nel main è: inizializzare il buffer, creare i consumatori, leggere e accodare tutte le operazioni, accodare un terminatore per ogni consumatore, aspettare tutti i consumatori e infine liberare le risorse condivise.

    ```c
    graph_operation end = {.type = END_OPERATIONS};
    for (int i = 0; i < threads; i++)
    {
        enqueue_operation(&buffer, end);
    }

    for (int i = 0; i < threads; i++)
    {
        xpthread_join(consumers[i], NULL, __LINE__, __FILE__);
    }

    free(consumers);
    bounded_buffer_destroy(&buffer);
    ```

- Fare le `join` in un ciclo non rende sequenziale il lavoro dei consumatori: sono già stati avviati e lavorano in parallelo. Il main sta solo verificando che tutti abbiano terminato prima di distruggere il buffer o liberare il grafo.

## Gestione della memoria e allocazione dinamica

- paradigmi per la gestione della memoria
    - **Ownership**: indica chi è responsabile di una risorsa/memoria e quindi chi deve fare `free`.
    - **Caller-owned**: la funzione restituisce/passsa memoria al chiamante; il chiamante deve fare `free`.
    - **Callee-owned**: la funzione mantiene la proprietà e libera internamente la memoria.
    - **Borrowed pointer**: la funzione riceve un puntatore solo per usarlo; non deve fare `free`.
    - **Transferred ownership**: la proprietà passa da una funzione/oggetto a un altro; il vecchio proprietario non deve più liberarla.
    - **Shared ownership**: più parti usano la stessa memoria; in C va gestito manualmente, spesso con reference counting.
    - **Static/global lifetime**: memoria statica o globale; non si libera con `free`.
    - **Stack ownership**: variabili locali automatiche; vengono distrutte automaticamente uscendo dallo scope

- **Stack e heap**: le variabili locali automatiche (senza `static`), tipicamente sullo stack, cessano di esistere uscendo dal loro blocco o dalla funzione. La memoria dinamica sullo heap, ottenuta con `malloc`/`calloc`, può invece sopravvivere al ritorno della funzione: resta allocata finché non viene liberata. Per questo puoi restituire un puntatore a memoria dinamica, ma non l'indirizzo di una variabile locale automatica.

- un puntatore locale e il blocco puntato hanno durate distinte: in `arco *edge = checked_malloc(sizeof(*edge));`, la variabile `edge` è automatica, mentre l'arco è sullo heap. Uscire dalla funzione non libera l'arco; devi conservarne l'indirizzo per poterlo usare e liberare successivamente.

- il seguente codice dichiara un VLA (Variable Length Array): la dimensione viene calcolata a run-time. È valido nei compilatori C che supportano i VLA, ma non rispetta il requisito del progetto:
```c    
    int total_nodes = max_node_index + 1;
    struct uf_node nodes[total_nodes];
```

- nel progetto gli array e i dati del grafo devono essere allocati dinamicamente (`malloc`, `calloc`, `realloc`), con la sola eccezione del buffer produttore-consumatore. Evitare quindi VLA e array locali a dimensione fissa: con grafi grandi possono esaurire lo stack. L'allocazione dinamica permette di scegliere la dimensione a run-time, controllare il fallimento e gestire la durata della memoria con `free`. Variabili scalari, puntatori e piccole struct descrittive possono restare locali.

- `calloc` alloca memoria dinamica sullo heap e azzera tutti i byte. Il significato dello zero dipende dal tipo degli elementi: per `bool` è `false`, per `int` è `0`.

    ```c
    bool *locker = xcalloc(n, sizeof(*locker));
    // Tutti gli elementi locker[i], con 0 <= i < n, sono false.
    ```

    `locker` è il puntatore al blocco allocato; `locker[i]` è un booleano. `NULL` indica invece un puntatore nullo, non lo stato di un booleano. Sulle piattaforme del progetto anche i puntatori con tutti i byte a zero rappresentano `NULL`, ma questa rappresentazione non è garantita dal C su ogni piattaforma.

- la memoria va liberata con l'utilizzo di `free()` solo per la memoria ottenuta con `malloc`, `calloc` o `realloc`

- `free(edge)` libera il blocco di memoria puntato, ma non imposta `edge` a `NULL`: da quel momento non puoi più accedere all'arco tramite quel puntatore. `edge = NULL`, invece, modifica solo il puntatore e non libera memoria; se perdi l'ultimo riferimento al blocco prima di liberarlo, hai un memory leak. Quando serve mantenere la variabile dopo la liberazione:

    ```c
    free(edge);
    edge = NULL;
    ```

- assegnare `NULL` a un puntatore non aggiorna gli altri puntatori allo stesso oggetto: dopo `free` questi restano pendenti (dangling pointers). Nel grafo devi scollegare l'arco dalla lista della hash prima di liberarlo; `free(edge)` non aggiorna automaticamente la hash o le liste di adiacenza. Se `edge` è un parametro passato per valore, `edge = NULL` modifica soltanto la copia locale. `free(NULL)` è consentito e non fa nulla.

- operatori per l'allocazione di memoria
    - `malloc`: alloca un blocco di memoria senza pulirlo
    - `calloc`: alloca la memoria e la azzera completamente (imposta ogni byte a zero)
    - `realloc`: serve a modificare la dimensione di un blocco di memoria precedentemente allocato con `malloc` o `calloc`.

- `struct` Una struttura è un contenitore che raggruppa più variabili sotto un unico nome, quindi è un blocco di memoria che contiene tutti i suoi campi. I suoi campi possono essere dei valori oppure dei puntatori.
ad esempio
    ```c
        struct Persona {
            int eta;
            char sesso;
        };

        struct Persona p;
    ```
    `p` è una variabile che occupa un unico blocco di memoria che contiene i campi della `struct` in ordine, in questo caso un `int` e un ``char`

- un array è un blocco di elementi consecutivi `int a[3] = {10, 20, 30}`. Il nome `a`, nella maggior parte delle espressioni, viene convertito nell'indirizzo del primo elemento: `&a[0]`. Con `malloc` si ottiene un puntatore a un blocco di memoria dinamica: il puntatore da solo non contiene la lunghezza, che va conservata separatamente.

- array vs puntatore: ad esempio `arco *edge_list` è un puntatore a un arco, quindi serve memoria per un solo indirizzo, mentre `arco edge_list[10]` serve memoria per 10 `struct` di tipo `arco`. Un array quando viene passato a una funzione "decade" a puntatore, ovvero viene passato l'indirizzo del primo elemento

- anche un puntatore al primo elemento di un array può essere usato con gli indici: `p[i]` equivale a `*(p + i)`. Non serve che l'array sia dichiarato con `[]`: può essere allocato con `malloc` o `calloc`. Il puntatore deve essere valido e l'indice nei limiti; `[3]` indica il quarto elemento, quindi devono esserci almeno quattro elementi. C non controlla automaticamente i limiti.

    ```c
    bfs_node *nodes = bfs(graph, u, true);
    bool reached = nodes[3].visited; // valido se graph->node_count > 3
    free(nodes);
    ```

- un puntatore non indica da solo se punta a un singolo oggetto, a un array o alla testa di una lista concatenata. In una lista concatenata i nodi possono essere sparsi in memoria: per raggiungere i successori devi seguire `next`; `head[3]` non equivale al quarto nodo della lista.

- Passaggio di parametri: **struct vs puntatore**

    | Parametro di `f` | Chiamata | Effetto |
    |---|---|---|
    | `graph_operation op` | `f(operation)` | Copia la struct; usa `op.type`. Modificare la copia non cambia l'originale. |
    | `graph_operation *op` | `f(&operation)` | Copia l'indirizzo; usa `op->type`. Può modificare la struct originale. |
    | `const graph_operation *op` | `f(&operation)` | Evita la copia della struct e permette sola lettura tramite `op`. |

    In C i parametri sono sempre passati per valore: anche il puntatore è una copia locale. Assegnare `op = NULL` non cambia il puntatore del chiamante.

- Assegnare una `struct` per valore crea una copia indipendente dei suoi campi, ma gli eventuali puntatori copiati continuano a riferirsi agli stessi oggetti originali (shallow copy).

- `segmentation fault` significa che sto provando ad accedere a una zona di memoria che non fa parte del mio programma

- Dereferenziare un array di puntatori (*array) restituisce il primo puntatore contenuto; dereferenziarlo nuovamente (**array) permette di accedere all’oggetto puntato.


## Gestione errori in C

- `assert(condizione)` (da `<assert.h>`) serve per condizioni che devono essere sempre vere in un programma corretto: se sono false, c'è un errore di programmazione. Esempio: `assert(graph != NULL)` in una funzione interna che richiede un grafo valido. Se la condizione è falsa, stampa una diagnosi su `stderr` e chiama `abort`, terminando l'intero programma; se è vera, prosegue.

- usa un normale `if` per input non validi, arco non trovato, file non apribile o allocazione fallita: sono situazioni previste da gestire restituendo un esito o terminando con un errore esplicativo secondo le specifiche. Esempio: `if (edge == NULL) return false;` quando una ricerca può non trovare l'arco.

- gli `assert` vengono rimossi compilando con `-DNDEBUG`: non usarli per validare gli input o eseguire operazioni necessarie. La loro condizione non deve avere effetti collaterali, come modificare il grafo o chiamare una funzione che deve comunque essere eseguita.

- **Quando usarlo.** Metti un `assert` dove il codice dovrebbe garantire una proprietà interna, per esempio all'ingresso di una funzione o dopo un'operazione che deve riuscire. Nel buffer il mutex resta acquisito tra il controllo dello spazio e l'inserimento. Se l'inserimento fallisce, l'assert segnala un bug nel protocollo.

    ```c
    bool inserted = circular_buffer_push(&buffer->queue, &operation);
    assert(inserted);
    ```

    La chiamata a `circular_buffer_push` resta fuori dall'assert, così l'inserimento avviene anche con `-DNDEBUG`.

- `return false;` esce soltanto dalla funzione corrente e restituisce un esito al chiamante, che decide come proseguire. `printf`/`fprintf` stampano un messaggio ma non interrompono il normale flusso del programma. Un `assert` fallito, invece, termina tutto il programma: segnala un bug, non un normale esito negativo.

- in C gli errori vengono spesso rappresentati come valori di ritorno e propagati manualmente.
Non vengono "lanciati" automaticamente come le eccezioni Javascript

- `fprintf(stderr, ...)` stampa un messaggio scelto

- `errno` è un messaggio di errore che viene scritto (in una variabile globale) da funzioni di libreria o di sistema a seguito di un errore

- `perror(etichetta)` stampa `<etichetta> + errno`

- `exit` termina immediatamente il programma in modo controllato. Fare il `return` nel main equivale a un exit.
In altre parole `exit()` termina direttamente tutto il programma da qualunque funzione, mentre con `return` devi propagare l’errore fino a `main`.

- `abort` termina il programma in modo anomalo e immediato

- printf() stampa sempre su stdout:

    ```c
    printf("Ciao %d\n", x);
    ```

- fprintf() stampa su uno stream scelto:
    ```c
    fprintf(stdout, "Ciao\n");
    fprintf(stderr, "Errore\n");
    fprintf(file, "Nel file\n");
    ```


## Concorrenza e race conditions

- una data race nasce quando due thread accedono alla stessa posizione di memoria senza sincronizzazione e almeno uno la modifica.
