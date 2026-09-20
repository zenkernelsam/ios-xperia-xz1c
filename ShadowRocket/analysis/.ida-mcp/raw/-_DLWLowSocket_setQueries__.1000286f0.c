// -[DLWLowSocket setQueries:] @ 0x1000286f0 size=0xc
void __cdecl -[DLWLowSocket setQueries:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queries, a3);
}