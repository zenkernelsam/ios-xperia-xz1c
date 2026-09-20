// -[GCDAsyncSocket sslContext] @ 0x10022147c
SSLContext *__cdecl -[GCDAsyncSocket sslContext](GCDAsyncSocket *self, SEL a2)
{
  SSLContext *result; // x0

  result = (SSLContext *)dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey);
  if ( result )
    return self->sslContext;
  return result;
}
