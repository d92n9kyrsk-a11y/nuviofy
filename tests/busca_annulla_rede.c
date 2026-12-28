// Casa (2026-12-27): B66, the network side of busca_annulla.c. A unit of its own, so that it wins over the
// weak rede_cancelar_com of descoberta.c the way rede.c does in the app.
_Thread_local volatile int *meuCancela;
void rede_cancelar_com(volatile int *c) { meuCancela = c; }
// Casa (2026-12-28): what descoberta.c calls since the director and writers of a page (equipe.c) and the person's own
// country (ondever.c): neither has a part in this test.
void equipe_guardar(const char *id, const char *json, int serie) { (void)id; (void)json; (void)serie; }
void ondever_pais(char *out, unsigned capacity) { if (capacity > 2) { out[0] = 'I'; out[1] = 'T'; out[2] = 0; } }
