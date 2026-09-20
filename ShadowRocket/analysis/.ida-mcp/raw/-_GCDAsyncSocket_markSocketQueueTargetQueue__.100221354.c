// -[GCDAsyncSocket markSocketQueueTargetQueue:] @ 0x100221354
void __cdecl -[GCDAsyncSocket markSocketQueueTargetQueue:](GCDAsyncSocket *self, SEL a2, id a3)
{
  dispatch_queue_set_specific((dispatch_queue_t)a3, self->IsOnSocketQueueOrTargetQueueKey, self, 0);
}
