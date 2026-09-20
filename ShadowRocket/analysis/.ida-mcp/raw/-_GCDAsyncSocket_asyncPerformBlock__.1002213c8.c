// -[GCDAsyncSocket asyncPerformBlock:] @ 0x1002213c8
void __cdecl -[GCDAsyncSocket asyncPerformBlock:](GCDAsyncSocket *self, SEL a2, id a3)
{
  dispatch_async((dispatch_queue_t)self->socketQueue, a3);
}
