// -[DLWDispatchTimer setQueue:] @ 0x1001d96a8
void __cdecl -[DLWDispatchTimer setQueue:](DLWDispatchTimer *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}
