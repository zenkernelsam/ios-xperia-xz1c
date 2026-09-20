// -[GCDAsyncSocket ssl_pending] @ 0x1002210b4
unsigned __int64 __cdecl -[GCDAsyncSocket ssl_pending](GCDAsyncSocket *self, SEL a2)
{
  unsigned __int64 result; // x0
  OpenSSLContext *opensslContext; // x8
  size_t bufferSize; // [xsp+8h] [xbp-8h] BYREF

  if ( (self->config & 0x20) != 0 )
  {
    opensslContext = self->opensslContext;
    if ( opensslContext )
      return (int)sub_10035D164(opensslContext->var0);
    else
      return 0;
  }
  else
  {
    result = (unsigned __int64)self->sslContext;
    if ( result )
    {
      bufferSize = 0;
      SSLGetBufferedReadSize((SSLContextRef)result, &bufferSize);
      return bufferSize;
    }
  }
  return result;
}
