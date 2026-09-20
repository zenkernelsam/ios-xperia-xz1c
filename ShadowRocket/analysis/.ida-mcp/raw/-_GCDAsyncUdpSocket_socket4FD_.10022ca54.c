// -[GCDAsyncUdpSocket socket4FD] @ 0x10022ca54
int __cdecl -[GCDAsyncUdpSocket socket4FD](GCDAsyncUdpSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket4FD;
  else
    return -1;
}
