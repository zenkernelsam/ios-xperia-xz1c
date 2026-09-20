// -[DLWKcpSession setFlushTimer:] @ 0x100170ea4 size=0x14
void __cdecl -[DLWKcpSession setFlushTimer:](DLWKcpSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_flushTimer, a3);
}