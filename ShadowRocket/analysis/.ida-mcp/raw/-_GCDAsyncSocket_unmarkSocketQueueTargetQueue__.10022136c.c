// -[GCDAsyncSocket unmarkSocketQueueTargetQueue:] @ 0x10022136c
void __cdecl -[GCDAsyncSocket unmarkSocketQueueTargetQueue:](GCDAsyncSocket *self, SEL a2, id a3)
{
  dispatch_queue_set_specific((dispatch_queue_t)a3, self->IsOnSocketQueueOrTargetQueueKey, 0, 0);
}
