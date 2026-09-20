// -[DLWMuxSocket asyncPerformBlock:] @ 0x100050ff8
void __cdecl -[DLWMuxSocket asyncPerformBlock:](DLWMuxSocket *self, SEL a2, id a3)
{
  dispatch_async((dispatch_queue_t)self->socketQueue, a3);
}
