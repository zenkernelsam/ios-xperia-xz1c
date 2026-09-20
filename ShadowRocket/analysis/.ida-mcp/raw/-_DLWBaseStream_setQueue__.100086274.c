// -[DLWBaseStream setQueue:] @ 0x100086274
void __cdecl -[DLWBaseStream setQueue:](DLWBaseStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}
