// -[DLWMuxSession setIdleTimer:] @ 0x1000bcb38 size=0xc
void __cdecl -[DLWMuxSession setIdleTimer:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_idleTimer, a3);
}