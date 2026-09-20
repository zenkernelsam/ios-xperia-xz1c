// -[DLWQuicSocket socket4FD] @ 0x1000454d0
int __cdecl -[DLWQuicSocket socket4FD](DLWQuicSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket4FD;
  else
    return -1;
}
