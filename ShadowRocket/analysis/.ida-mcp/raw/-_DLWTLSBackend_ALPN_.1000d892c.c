// -[DLWTLSBackend ALPN] @ 0x1000d892c size=0x70
id __cdecl -[DLWTLSBackend ALPN](DLWTLSBackend *self, SEL a2)
{
  OpenSSLContext *ossl; // x8

  ossl = self->ossl;
  if ( ossl && ossl->var0 )
    sub_10035E8E4(ossl->var0);
  return objc_autoreleaseReturnValue(CFSTR("-"));
}