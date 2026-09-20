// -[GCDAsyncUdpSocket unmarkSocketQueueTargetQueue:] @ 0x10022c9b8
void __cdecl -[GCDAsyncUdpSocket unmarkSocketQueueTargetQueue:](GCDAsyncUdpSocket *self, SEL a2, id a3)
{
  dispatch_queue_set_specific((dispatch_queue_t)a3, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
}
