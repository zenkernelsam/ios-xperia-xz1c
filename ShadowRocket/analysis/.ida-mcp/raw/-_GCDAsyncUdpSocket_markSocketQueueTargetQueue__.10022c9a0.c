// -[GCDAsyncUdpSocket markSocketQueueTargetQueue:] @ 0x10022c9a0
void __cdecl -[GCDAsyncUdpSocket markSocketQueueTargetQueue:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  dispatch_queue_set_specific((dispatch_queue_t)a3, self->IsOnSocketQueueOrTargetQueueKey, self, 0);
}
