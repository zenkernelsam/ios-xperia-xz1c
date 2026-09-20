// -[GCDAsyncSocket socket6FD] @ 0x100221448
int __cdecl -[GCDAsyncSocket socket6FD](GCDAsyncSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket6FD;
  else
    return -1;
}
