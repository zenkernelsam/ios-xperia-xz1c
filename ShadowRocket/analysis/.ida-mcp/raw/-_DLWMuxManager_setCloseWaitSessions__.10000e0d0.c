// -[DLWMuxManager setCloseWaitSessions:] @ 0x10000e0d0 size=0xc
void __cdecl -[DLWMuxManager setCloseWaitSessions:](DLWMuxManager *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_closeWaitSessions, a3);
}