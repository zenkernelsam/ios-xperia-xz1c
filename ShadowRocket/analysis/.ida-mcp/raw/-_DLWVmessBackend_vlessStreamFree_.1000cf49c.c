// -[DLWVmessBackend vlessStreamFree] @ 0x1000cf49c size=0x60
void __cdecl -[DLWVmessBackend vlessStreamFree](DLWVmessBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x0

  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") & 0xF67FFFFF);
  ossl = self->ossl;
  if ( ossl )
  {
    OpenSSLFree(ossl);
    self->ossl = 0;
  }
  if ( self->vless_stream )
    VLESS_STREAM_free();
  self->vless_stream = 0;
}