# Foresta di copertura minima (MSF)

## Quando cancello un arco

Se l'arco era fuori dalla MSF, lo tolgo da `gHash` e da `vicini` e ho finito. Se era nella MSF, l'albero si spezza in due. Parto da `u` e da `v` con due code e faccio un passo di BFS per parte finché una delle due finisce.

`bfs_step` prende il primo nodo in coda e mette in fondo i vicini con `msf == true`, saltando il padre. La coda cresce man mano e tiene anche i nodi già estratti. Quando una visita finisce, ho già la lista dei nodi di quel lato.

Ordino i nodi del lato che ha finito per primo. `find_replacement_edge` guarda i loro vicini e cerca l'arco meno pesante che esce da quel lato. Uso `bsearch` per capire se un vicino è fuori, poi vado nella hash una volta sola per recuperare l'arco scelto.

Se trovo un arco lo metto nella MSF. Altrimenti i due pezzi restano separati (componenti on connesse). Quello col minimo originale tiene il vecchio ID e `split_component` aggiorna `cCon` solo per l'altro. Se l'altro è il lato grande, prima finisco la sua BFS.

## Quando aggiungo un arco

Se i due nodi sono in componenti diverse, aggiungo l'arco alla MSF e unisco le componenti. Se sono già nella stessa componente, uso `bfs` da `u` e mi fermo appena accodo `v`. Risalgo i padri per trovare l'arco più pesante del cammino e lo sostituisco se quello nuovo pesa meno.

## Come lavorano i thread

Uso un buffer FIFO per passare le operazioni dal produttore ai consumatori. Il buffer ha un mutex e due variabili di condizione. Se è pieno si ferma il produttore, se è vuoto aspettano i consumatori. L'implementazione è la tipica "produttore-consumatori" vista anche ad AESO.

Quando un consumatore prende un’operazione, controlla `u` e `v`, poi prende il mutex del `locker` e legge in `cCon` le componenti dei due nodi. Se ne trova una occupata, si mette in attesa e lascia libero il mutex. Quando si sveglia, rilegge `cCon` perché nel frattempo un altro thread può aver unito o diviso una componente. Appena le trova libere, le segna come occupate sotto lo stesso mutex. Se i due nodi sono nella stessa cmponente, basta un flag. A quel punto lascia il mutex del `locker` e lavora sul grafo. Gli altri thread devono aspettare prima di accedere alle liste di adiacenza dei nodi di quelle componenti.

Anche lavorando su componenti diverse, due thread possono finire nello stesso bucket di `gHash`. Per accedere al bucket `i` uso il mutex `i % nmutex`, con `nmutex` impostato da `-M`. Il thread lo prende dopo aver prenotato le componenti e lo rilascia appena ha finito con il bucket. Quando cancella un arco, lo tiene dalla ricerca fino alla rimozione, perché in quel tratto usa ancora il puntatore all’elemento precedente della lista.

Per aggiornare `cCon` il consumatore va a riprende il mutex del `locker`. Se sta dividendo una componente, segna come occupato anche il nuovo ID prima di scriverlo in `cCon`.

`add_edge` e `remove_edge` restituiscono l’esito e le variazioni di `edge_count`, `numCoCo` e `costoMSF`. Il consumatore prende `counters_mutex` e, se l’operazione è valida, aggiorna i tre contatori. Poi stampa l’esito mentre ha ancora il mutex. Per un’operazione invalida stampa `0`. Dopo la stampa, se aveva prenotato delle componenti, libera sia gli ID prenotati all’inizio sia quelli attuali e sveglia i thread in attesa.

Ad esempio, con le componenti `{1, 2, 3}` e `{8, 9, 10}`, `- 1 2` e `+ 8 10 4` possono procedere insieme. Se per accedere alla hash serve lo stesso mutex, uno dei due aspetta che l’altro abbia finito con il bucket. `+ 2 8 4`, invece, deve aspettare che siano libere entrambe le componenti. Quando due consumatori vogliono lavorare sulla stessa componente, parte quello che riesce a prenotarla per primo.
