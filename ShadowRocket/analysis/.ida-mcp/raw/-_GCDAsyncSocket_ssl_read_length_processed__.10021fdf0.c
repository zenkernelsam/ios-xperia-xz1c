// -[GCDAsyncSocket ssl_read:length:processed:] @ 0x10021fdf0
int __cdecl -[GCDAsyncSocket ssl_read:length:processed:](
        GCDAsyncSocket *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        unsigned __int64 *a5)
{
  if ( (self->config & 0x20) != 0 )
    return OpenSSLRead(&self->opensslContext->var0, (__int64)a3, a4, a5);
  else
    return SSLRead(self->sslContext, a3, a4, a5);
}
