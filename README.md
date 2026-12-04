# Foresta di copertura minima (MSF)

## Quando viene cancellato un arco

Se l'arco `(u, v)` faceva parte della MSF, appena lo tolgo, l'albero che lo conteneva si spezza in due. Per vedere quali nodi sono rimasti dalla parte di `u` e quali dalla parte di `v`, `remove_edge` faccio due BFS, una per estremo. In entrambe le visite segue solo gli archi della MSF, cioè quelli con `msf == true` nelle liste `vicini`.

Per la visita usiamo una coda circolare FIFO e un array di booleani, uno per nodo. Mettiamo in coda il nodo di partenza e lo segniamo subito come visitato. Poi prendiamo un nodo dalla coda, guardiamo i suoi vicini e accodiamo quelli che possiamo raggiungere e che non abbiamo ancora segnato. Segnarli quando entrano in coda evita di inserirli due volte.

Alla fine teniamo i due array dei visitati, `Lu` per la visita partita da `u` e `Lv` per quella partita da `v`. Per esempio, `Lu[i]` ci dice se abbiamo raggiunto il nodo `i` partendo da `u`. A questo punto guardiamo gli archi che partono dai nodi di `Lu` e arrivano in `Lv`, cercando quello che pesa meno. Se c'è, entra nella MSF. Se non c'è, i due gruppi rimangono seprati anche nel grafo. In quel caso aggiorniamo `cCon` usando come ID di ogni componente il suo nodo più piccolo.

## Come lavorano i thread

Il produttore mette le operazioni nel buffer FIFO e i consumatori le prendono da lì. Il buffer ha un mutex e due variabili di condizione. Il produttore aspetta se lo trova pieno, i consumatori aspettano se lo trovano vuoto.

Dopo aver controllato `u` e `v`, il consumatore guarda in `cCon` a quali componenti appartengono. Lo fa con il mutex del `locker`. Se una delle due è occupata, aspetta sulla variabile di condizione e nel frattempo lascia libero il mutex. Al risveglio rilegge `cCon`, perché un altro thread può aver fuso o diviso una componente durante l'attesa. Appena le componenti sono libere, le segna entrambe come occupate sotto lo stesso mutex. Se `u` e `v` sono nella stessa componente basta un flag. Poi lascia il mutex e lavora sul grafo. Finché tiene la prenotazione, gli altri thread aspettano prima di poter accedere alle liste di adiacenza di quei nodi.

Due archi di componenti diverse possono comunque trovarsi nello stesso bucket di `gHash`. Per questo, quando accede alla lista del bucket `i`, il thread prende il mutex `i % nmutex`, con `nmutex` impostato da `-M`. Quando cancella un arco, tiene quel mutex dalla ricerca fino alla rimozione. Così un altro thread non può cambiare la lista mentre il primo sta ancora usando il puntatore all'arco precedente. Il thread prende il mutex del bucket solo dopo aver prenotato le componenti e lo lascia appena finito l'accesso alla lista.

Se dobbiamo aggiornare `cCon`, riprendiamo il mutex del `locker`. In caso di divisione, segniamo come occupato anche il nuovo ID prima di scriverlo in `cCon`. I contatori `edge_count`, `numCoCo` e `costoMSF` hanno un loro mutex, usato sia per aggiornarli sia per leggerli durante la `printf`. Una riga può già includere parte degli aggiornamenti di un'altra operazone in corso. Dopo la stampa liberiamo sia gli ID prenotati all'inizio sia quelli attuali, poi facciamo un broadcast per svegliare chi sta aspettando.

Prendiamo due componenti separate, `{1, 2, 3}` e `{8, 9, 10}`. La rimozione `- 1 2` e l'aggiunta `+ 8 10 4` possono andare avanti insieme, anche se per un breve accesso alla hash devono aspettarsi quando usano lo stesso mutex. Un'aggiunta come `+ 2 8 4` ha bisogno di entrambe le componenti e deve aspettare che siano libere. Quando due consumatori vogliono lavorare sulla stessa componente, parte per primo quello che riesce a prenotarla.
