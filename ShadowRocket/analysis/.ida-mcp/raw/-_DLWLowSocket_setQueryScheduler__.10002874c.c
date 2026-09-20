// -[DLWLowSocket setQueryScheduler:] @ 0x10002874c size=0xc
void __cdecl -[DLWLowSocket setQueryScheduler:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queryScheduler, a3);
}