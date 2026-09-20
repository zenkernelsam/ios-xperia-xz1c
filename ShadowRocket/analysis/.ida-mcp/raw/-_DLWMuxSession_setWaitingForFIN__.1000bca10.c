// -[DLWMuxSession setWaitingForFIN:] @ 0x1000bca10 size=0x8
void __cdecl -[DLWMuxSession setWaitingForFIN:](DLWMuxSession *self, SEL a2, bool a3)
{
  self->_waitingForFIN = a3;
}