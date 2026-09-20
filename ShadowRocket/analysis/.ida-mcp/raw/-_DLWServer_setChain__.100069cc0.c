// -[DLWServer setChain:] @ 0x100069cc0
void __cdecl -[DLWServer setChain:](DLWServer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_chain, a3);
}
