// -[DLWLowSocket setCache:] @ 0x100028664 size=0xc
void __cdecl -[DLWLowSocket setCache:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_cache, a3);
}