// -[GCDAsyncUdpSocket socket6FD] @ 0x10022ca88
int __cdecl -[GCDAsyncUdpSocket socket6FD](GCDAsyncUdpSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket6FD;
  else
    return -1;
}
