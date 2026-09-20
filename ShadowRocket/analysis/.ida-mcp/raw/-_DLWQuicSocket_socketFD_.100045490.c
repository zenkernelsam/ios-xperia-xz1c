// -[DLWQuicSocket socketFD] @ 0x100045490
int __cdecl -[DLWQuicSocket socketFD](DLWQuicSocket *self, SEL a2)
{
  int result; // w0

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return -1;
  result = self->socket4FD;
  if ( result == -1 )
    return self->socket6FD;
  return result;
}
