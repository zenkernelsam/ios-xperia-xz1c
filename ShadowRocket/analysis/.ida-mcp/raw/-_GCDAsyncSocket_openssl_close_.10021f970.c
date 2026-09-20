// -[GCDAsyncSocket openssl_close] @ 0x10021f970
void __cdecl -[GCDAsyncSocket openssl_close](GCDAsyncSocket *self, SEL a2)
{
  OpenSSLContext *opensslContext; // x0

  opensslContext = self->opensslContext;
  if ( opensslContext )
  {
    OpenSSLFree(opensslContext);
    self->opensslContext = 0;
  }
}
