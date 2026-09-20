// -[GCDAsyncSocket ssl_write:length:processed:] @ 0x10021fdc4
int __cdecl -[GCDAsyncSocket ssl_write:length:processed:](
        GCDAsyncSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        unsigned __int64 *a5)
{
  if ( (self->config & 0x20) != 0 )
    return OpenSSLWrite(&self->opensslContext->var0, (__int64)a3, a4, a5);
  else
    return SSLWrite(self->sslContext, a3, a4, a5);
}
