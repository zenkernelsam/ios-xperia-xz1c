// -[DLWMuxSession setWritesPaused:] @ 0x1000bc9f0 size=0x8
void __cdecl -[DLWMuxSession setWritesPaused:](DLWMuxSession *self, SEL a2, bool a3)
{
  self->_writesPaused = a3;
}