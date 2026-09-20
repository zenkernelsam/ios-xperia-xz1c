// -[GCDAsyncSocket ssl_version] @ 0x100221168
unsigned int __cdecl -[GCDAsyncSocket ssl_version](GCDAsyncSocket *self, SEL a2)
{
  SSLContext *sslContext; // x0
  OpenSSLContext *opensslContext; // x8
  SSLProtocol protocol; // [xsp+Ch] [xbp-4h] BYREF

  if ( (self->config & 0x20) != 0 )
  {
    opensslContext = self->opensslContext;
    if ( opensslContext )
      LODWORD(sslContext) = sub_100367A60(opensslContext->var0, a2);
    else
      LODWORD(sslContext) = 0;
  }
  else
  {
    sslContext = self->sslContext;
    if ( sslContext )
    {
      protocol = kSSLProtocolUnknown;
      SSLGetNegotiatedProtocolVersion(sslContext, &protocol);
      LODWORD(sslContext) = 0;
      if ( (unsigned int)(protocol - 4) <= 6 )
        LODWORD(sslContext) = dword_1005C93E4[protocol - 4];
    }
  }
  return (unsigned int)sslContext;
}
