// -[DLWLwipSocket asyncPerformBlock:] @ 0x100014ba4 size=0xc
void __cdecl -[DLWLwipSocket asyncPerformBlock:](DLWLwipSocket *self, SEL a2, id a3)
{
  dispatch_async((dispatch_queue_t)self->socketQueue, a3);
}