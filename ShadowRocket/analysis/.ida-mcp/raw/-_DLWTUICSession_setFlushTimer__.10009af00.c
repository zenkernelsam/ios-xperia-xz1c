// -[DLWTUICSession setFlushTimer:] @ 0x10009af00 size=0x14
void __cdecl -[DLWTUICSession setFlushTimer:](DLWTUICSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_flushTimer, a3);
}