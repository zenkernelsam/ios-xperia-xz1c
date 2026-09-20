// -[DLWHTTP3Session setFlushTimer:] @ 0x100058cfc size=0x14
void __cdecl -[DLWHTTP3Session setFlushTimer:](DLWHTTP3Session *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_flushTimer, a3);
}