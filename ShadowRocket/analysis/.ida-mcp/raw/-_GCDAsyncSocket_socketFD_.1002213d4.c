// -[GCDAsyncSocket socketFD] @ 0x1002213d4
int __cdecl -[GCDAsyncSocket socketFD](GCDAsyncSocket *self, SEL a2)
{
  int result; // w0

  if ( !dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return -1;
  result = self->socket4FD;
  if ( result == -1 )
    return self->socket6FD;
  return result;
}
