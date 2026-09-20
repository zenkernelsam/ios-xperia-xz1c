// -[DLWMuxSession setQueue:] @ 0x1000bcad8 size=0xc
void __cdecl -[DLWMuxSession setQueue:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}