// -[DLWTLSBackend backendHasFailed] @ 0x1000d8904 size=0x28
bool __cdecl -[DLWTLSBackend backendHasFailed](DLWTLSBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x8

  ossl = self->ossl;
  return ossl && ossl->var6 != 0;
}