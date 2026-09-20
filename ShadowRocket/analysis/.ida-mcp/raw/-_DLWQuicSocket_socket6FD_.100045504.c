// -[DLWQuicSocket socket6FD] @ 0x100045504
int __cdecl -[DLWQuicSocket socket6FD](DLWQuicSocket *self, SEL a2)
{
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return self->socket6FD;
  else
    return -1;
}
