// -[GCDShadowTLSParser handshake3:buffer:length:processed:] @ 0x10023615c
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDShadowTLSParser handshake3:buffer:length:processed:](
        GCDShadowTLSParser *self,
        SEL a2,
        int a3,
        char *a4,
        unsigned __int64 a5,
        unsigned __int64 *a6)
{
  shadowtls_hamc_s *hmac; // x24
  signed __int64 result; // x0
  unsigned __int16 v10; // w0
  unsigned __int16 v11; // w21
  int v12; // w8
  char *v13; // x0
  __int128 v14; // q1
  NSString *v15; // x23
  const char *v16; // x22
  size_t v17; // x0
  CC_LONG v18; // w0
  unsigned __int8 v19; // w0
  char v20; // w8
  size_t v21; // x0
  char v22; // w8
  int v23; // w8
  char *v25; // x23
  __int64 v26; // x8
  __int64 v27; // x10
  int v28; // w8
  CC_SHA256_CTX c; // [xsp+8h] [xbp-A8h] BYREF

  hmac = self->hmac;
  result = -[GCDShadowTLSParser readFrame:buffer:length:processed:](
             self,
             "readFrame:buffer:length:processed:",
             *(_QWORD *)&a3,
             a4,
             a5,
             a6);
  if ( !result )
  {
    v10 = (unsigned __int16)-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    v11 = v10;
    v12 = self->ssl_header[0];
    if ( v12 == 23 )
    {
      v22 = hmac[2].var1.var0.data[10];
      LOBYTE(hmac[2].var1.var0.data[10]) = v22 & 0xFE;
      v23 = v22 & 4;
      if ( v10 >= 5u && v23 != 0 )
      {
        v25 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
        CC_SHA1_Update(&hmac->var1.var0, v25 + 4, v11 - 4);
        hmac_sha1_sum((_DWORD)hmac + 4, (unsigned __int8 *)&hmac[2].var1.var0.data[5]);
        if ( hmac[2].var1.var0.data[5] == *(_DWORD *)v25 )
        {
          -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", 4);
          v26 = 0;
          v27 = (unsigned __int16)(v11 - 4);
          do
          {
            v25[v26 + 4] ^= hmac[1].var1.var1[(v26 & 0x1F) + 56];
            ++v26;
          }
          while ( v27 != v26 );
          *(_WORD *)&self->ssl_header[3] = __rev16(v27);
          LOBYTE(hmac[2].var1.var0.data[10]) |= 1u;
        }
      }
    }
    else if ( v12 == 22 )
    {
      v13 = -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer");
      if ( v11 >= 0x27u && *v13 == 2 )
      {
        LOBYTE(hmac[2].var1.var0.data[10]) |= 4u;
        v14 = *(_OWORD *)(v13 + 22);
        *(_OWORD *)&hmac[2].var1.var0.h4 = *(_OWORD *)(v13 + 6);
        *(_OWORD *)&hmac[2].var1.var0.data[1] = v14;
        v15 = objc_retainAutoreleasedReturnValue(-[GCDShadowTLSParser password](self, "password"));
        v16 = -[NSString UTF8String](objc_retainAutorelease(v15), "UTF8String");
        objc_release(v15);
        v17 = strlen(v16);
        hmac_sha1_init(&hmac->var1, v16, v17);
        CC_SHA1_Update(&hmac->var1.var0, &hmac[2].var1.var0.h4, 0x20u);
        CC_SHA256_Init(&c);
        v18 = strlen(v16);
        CC_SHA256_Update(&c, v16, v18);
        CC_SHA256_Update(&c, &hmac[2].var1.var0.h4, 0x20u);
        CC_SHA256_Final(&hmac[1].var1.var1[56], &c);
        v19 = -[GCDShadowTLSParser supportsTLS13](self, "supportsTLS13");
        v20 = hmac[2].var1.var0.data[10] & 0xDF | (32 * (v19 & 1));
        LOBYTE(hmac[2].var1.var0.data[10]) = v20;
        if ( (v19 & 1) != 0 )
        {
          LOBYTE(hmac[2].var1.var0.data[10]) = v20 | 1;
          v21 = strlen(v16);
          hmac_sha1_init(&hmac->var2, v16, v21);
          CC_SHA1_Update((CC_SHA1_CTX *)&hmac->var2, &hmac[2].var1.var0.h4, 0x20u);
          CC_SHA1_Update((CC_SHA1_CTX *)&hmac->var2, "C", 1u);
        }
      }
    }
    v28 = *(_DWORD *)self->ssl_header;
    a4[4] = self->ssl_header[4];
    *(_DWORD *)a4 = v28;
    LOBYTE(hmac[2].var1.var0.data[10]) |= 8u;
    return 5;
  }
  return result;
}
