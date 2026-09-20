// -[DLWMuxSession setQueueStreamIds:] @ 0x1000bcb00 size=0xc
void __cdecl -[DLWMuxSession setQueueStreamIds:](DLWMuxSession *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queueStreamIds, a3);
}