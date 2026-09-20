// -[DLWLowSocket setQueue:] @ 0x1000286b4 size=0xc
void __cdecl -[DLWLowSocket setQueue:](DLWLowSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}