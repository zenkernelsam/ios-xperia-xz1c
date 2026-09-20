// -[DLWMuxSession setReadsPaused:] @ 0x1000bc9e0 size=0x8
void __cdecl -[DLWMuxSession setReadsPaused:](DLWMuxSession *self, SEL a2, bool a3)
{
  self->_readsPaused = a3;
}