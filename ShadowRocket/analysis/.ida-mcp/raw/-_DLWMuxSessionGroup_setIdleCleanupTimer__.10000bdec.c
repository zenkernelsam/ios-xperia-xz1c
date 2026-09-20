// -[DLWMuxSessionGroup setIdleCleanupTimer:] @ 0x10000bdec size=0xc
void __cdecl -[DLWMuxSessionGroup setIdleCleanupTimer:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_idleCleanupTimer, a3);
}