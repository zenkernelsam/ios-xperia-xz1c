// -[GCDShadowTLSParser read3:buffer:length:processed:] @ 0x1002363c4
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDShadowTLSParser read3:buffer:length:processed:](
        GCDShadowTLSParser *self,
        SEL a2,
        int a3,
        char *a4,
        unsigned __int64 a5,
        unsigned __int64 *a6)
{
  shadowtls_hamc_s *hmac; // x25
  signed __int64 result; // x0
  unsigned __int64 v8; // x20
  __int64 v10; // x22
  char v12; // w8
  NSString *v13; // x23
  const char *v14; // x24
  size_t v15; // x0
  unsigned __int8 v16; // w8
  GCDAsyncSocketPreBuffer *preBuffer; // x0

  hmac = self->hmac;
  if ( (hmac[2].var1.var0.data[10] & 1) == 0 )
    goto LABEL_2;
  v8 = a5;
  v10 = *(_QWORD *)&a3;
  result = -[GCDShadowTLSParser readFrame:buffer:length:processed:](
             self,
             "readFrame:buffer:length:processed:",
             *(_QWORD *)&a3,
             a4,
             a5,
             a6);
  if ( !result )
  {
    if ( (hmac[2].var1.var0.data[10] & 4) != 0 )
    {
      if ( -[GCDShadowTLSParser verifyApplicationData:](self, "verifyApplicationData:", 0) )
      {
        -[GCDAsyncSocketPreBuffer reset](self->preBuffer, "reset");
        v12 = hmac[2].var1.var0.data[10];
        BYTE1(hmac[2].var1.var0.data[10]) = 0;
        LOBYTE(hmac[2].var1.var0.data[10]) = v12 & 0xB7 | 0x40;
        return 0;
      }
      LOBYTE(hmac[2].var1.var0.data[10]) &= ~4u;
      v13 = objc_retainAutoreleasedReturnValue(-[GCDShadowTLSParser password](self, "password"));
      v14 = -[NSString UTF8String](objc_retainAutorelease(v13), "UTF8String");
      objc_release(v13);
      v15 = strlen(v14);
      hmac_sha1_init(&hmac->var1, v14, v15);
      CC_SHA1_Update(&hmac->var1.var0, &hmac[2].var1.var0.h4, 0x20u);
      CC_SHA1_Update(&hmac->var1.var0, "S", 1u);
    }
    v16 = -[GCDShadowTLSParser verifyApplicationData:](self, "verifyApplicationData:", 1);
    preBuffer = self->preBuffer;
    if ( (v16 & 1) == 0 )
    {
      -[GCDAsyncSocketPreBuffer reset](preBuffer, "reset");
      -[GCDShadowTLSParser sendTLSAlert:](self, "sendTLSAlert:", v10);
LABEL_2:
      *__error() = 54;
      return -1;
    }
    if ( -[GCDAsyncSocketPreBuffer availableBytes](preBuffer, "availableBytes") < v8 )
      v8 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    memcpy(a4, -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"), v8);
    -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v8);
    LOBYTE(hmac[2].var1.var0.data[10]) |= 8u;
    return v8;
  }
  return result;
}
