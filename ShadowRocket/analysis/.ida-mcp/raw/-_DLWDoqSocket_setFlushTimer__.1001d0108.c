// -[DLWDoqSocket setFlushTimer:] @ 0x1001d0108 size=0x14
void __cdecl -[DLWDoqSocket setFlushTimer:](DLWDoqSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_flushTimer, a3);
}