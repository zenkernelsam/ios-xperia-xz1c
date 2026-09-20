// -[DLWQuicSocket asyncPerformBlock:] @ 0x100045484
void __cdecl -[DLWQuicSocket asyncPerformBlock:](DLWQuicSocket *self, SEL a2, id a3)
{
  dispatch_async((dispatch_queue_t)self->socketQueue, a3);
}
