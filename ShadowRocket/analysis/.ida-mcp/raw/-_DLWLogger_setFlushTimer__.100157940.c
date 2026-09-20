// -[DLWLogger setFlushTimer:] @ 0x100157940
void __cdecl -[DLWLogger setFlushTimer:](DLWLogger *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_flushTimer, a3);
}
