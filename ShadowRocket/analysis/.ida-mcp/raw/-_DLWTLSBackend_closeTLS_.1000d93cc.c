// -[DLWTLSBackend closeTLS] @ 0x1000d93cc size=0x20
void __cdecl -[DLWTLSBackend closeTLS](DLWTLSBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x8

  ossl = self->ossl;
  if ( ossl )
  {
    self->ossl = 0;
    OpenSSLFree(ossl);
  }
}