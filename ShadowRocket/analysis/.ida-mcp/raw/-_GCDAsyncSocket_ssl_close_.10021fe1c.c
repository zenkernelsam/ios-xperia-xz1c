// -[GCDAsyncSocket ssl_close] @ 0x10021fe1c
void __cdecl -[GCDAsyncSocket ssl_close](GCDAsyncSocket *self, SEL a2)
{
  SSLContext *sslContext; // x0

  sslContext = self->sslContext;
  if ( sslContext )
  {
    SSLClose(sslContext);
    CFRelease(self->sslContext);
    self->sslContext = 0;
  }
}
