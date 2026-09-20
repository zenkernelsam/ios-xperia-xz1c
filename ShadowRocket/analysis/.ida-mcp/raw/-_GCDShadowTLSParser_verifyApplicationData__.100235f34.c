// -[GCDShadowTLSParser verifyApplicationData:] @ 0x100235f34
bool __cdecl -[GCDShadowTLSParser verifyApplicationData:](GCDShadowTLSParser *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w21
  shadowtls_hamc_s *hmac; // x22

  v3 = a3;
  hmac = self->hmac;
  CC_SHA1_Update(
    &hmac->var1.var0,
    -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
    (CC_LONG)-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes"));
  hmac_sha1_sum((_DWORD)hmac + 4, (unsigned __int8 *)&hmac[2].var1.var0.data[5]);
  if ( v3 )
    CC_SHA1_Update(&hmac->var1.var0, &hmac[2].var1.var0.data[5], 4u);
  return hmac[2].var1.var0.data[5] == *(_DWORD *)&self->ssl_header[5];
}
