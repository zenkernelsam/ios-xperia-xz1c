// -[GCDAsyncSocket socket4FD] @ 0x100221414
int __cdecl -[GCDAsyncSocket socket4FD](GCDAsyncSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket4FD;
  else
    return -1;
}
