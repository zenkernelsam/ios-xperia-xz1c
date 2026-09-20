// -[GCDAsyncSocket ssl_cipher] @ 0x10022110c
unsigned int __cdecl -[GCDAsyncSocket ssl_cipher](GCDAsyncSocket *self, SEL a2)
{
  SSLContext *sslContext; // x0
  OpenSSLContext *opensslContext; // x8
  SSLCipherSuite cipherSuite; // [xsp+Eh] [xbp-2h] BYREF

  if ( (self->config & 0x20) != 0 )
  {
    opensslContext = self->opensslContext;
    if ( opensslContext )
    {
      sslContext = (SSLContext *)sub_10035EF74(opensslContext->var0, a2);
      if ( sslContext )
        LODWORD(sslContext) = sub_100352710();
    }
    else
    {
      LODWORD(sslContext) = 0;
    }
  }
  else
  {
    sslContext = self->sslContext;
    if ( sslContext )
    {
      cipherSuite = 0;
      SSLGetNegotiatedCipher(sslContext, &cipherSuite);
      LODWORD(sslContext) = cipherSuite;
    }
  }
  return (unsigned int)sslContext;
}
