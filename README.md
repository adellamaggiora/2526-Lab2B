# Foresta di copertura minima (MSF)

## Quando cancello un arco

Se l'arco era fuori dalla MSF, lo tolgo da `gHash` e da `vicini` e ho finito. Se era nella MSF, l'albero si spezza in due. Parto da `u` e da `v` con due code e faccio un passo di BFS per parte finché una delle due finisce.

`bfs_step` prende il primo nodo in coda e mette in fondo i vicini con `msf == true`, saltando il padre. La coda cresce man mano e tiene anche i nodi già estratti. Quando una visita finisce, ho già la lista dei nodi di quel lato.

Ordino i nodi del lato che ha finito per primo. `find_replacement_edge` guarda i loro vicini e cerca l'arco meno pesante che esce da quel lato. Uso `bsearch` per capire se un vicino è fuori, poi vado nella hash una volta sola per recuperare l'arco scelto.

Se trovo un arco lo metto nella MSF. Altrimenti i due pezzi restano separati. Quello col minimo originale tiene il vecchio ID e `split_component` aggiorna `cCon` solo per l'altro. Se l'altro è il lato grande, prima finisco la sua BFS.

## Quando aggiungo un arco

Se i due nodi sono in componenti diverse, aggiungo l'arco alla MSF e unisco le componenti. Se sono già nella stessa componente, uso `bfs` da `u` e mi fermo appena accodo `v`. Risalgo i padri per trovare l'arco più pesante del cammino e lo sostituisco se quello nuovo pesa meno.

## Come lavorano i thread

Il produttore mette le operazioni nel buffer FIFO e i consumatori le prendono da lì. Il buffer ha un mutex e due variabili di condizione. Il produttore aspetta se lo trova pieno, i consumatori aspettano se lo trovano vuoto.

Dopo aver controllato `u` e `v`, il consumatore guarda in `cCon` a quali componenti appartengono. Lo fa con il mutex del `locker`. Se una delle due è occupata, aspetta sulla variabile di condizione e nel frattempo lascia libero il mutex. Al risveglio rilegge `cCon`, perché un altro thread può aver fuso o diviso una componente durante l'attesa. Appena le componenti sono libere, le segna entrambe come occupate sotto lo stesso mutex. Se `u` e `v` sono nella stessa componente basta un flag. Poi lascia il mutex e lavora sul grafo. Finché tiene la prenotazione, gli altri thread aspettano prima di poter accedere alle liste di adiacenza di quei nodi.

Due archi di componenti diverse possono comunque trovarsi nello stesso bucket di `gHash`. Per questo, quando accede alla lista del bucket `i`, il thread prende il mutex `i % nmutex`, con `nmutex` impostato da `-M`. Quando cancella un arco, tiene quel mutex dalla ricerca fino alla rimozione. Così un altro thread non può cambiare la lista mentre il primo sta ancora usando il puntatore all'arco precedente. Il thread prende il mutex del bucket solo dopo aver prenotato le componenti e lo lascia appena finito l'accesso alla lista.

Se devo aggiornare `cCon`, riprendo il mutex del `locker`. In caso di divisione, segno come occupato anche il nuovo ID prima di scriverlo in `cCon`.

`add_edge` e `remove_edge` restituiscono l'esito e di quanto cambiano `edge_count`, `numCoCo` e `costoMSF`. Il consumatore prende `counters_mutex`, aggiorna i tre valori se l'operazione è valida e stampa l'esito prima di lasciare il mutex. Per un'operazione invalida stampa `0` come esito. Dopo la stampa, se aveva prenotato delle componenti, libera sia gli ID prenotati all'inizio sia quelli attuali e sveglia i thread in attesa.

Prendiamo due componenti separate, `{1, 2, 3}` e `{8, 9, 10}`. La rimozione `- 1 2` e l'aggiunta `+ 8 10 4` possono andare avanti insieme, anche se per un breve accesso alla hash devono aspettarsi quando usano lo stesso mutex. Un'aggiunta come `+ 2 8 4` ha bisogno di entrambe le componenti e deve aspettare che siano libere. Quando due consumatori vogliono lavorare sulla stessa componente, parte per primo quello che riesce a prenotarla.
