// -[GCDShadowTLSParser read:buffer:length:processed:] @ 0x100235784
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDShadowTLSParser read:buffer:length:processed:](
        GCDShadowTLSParser *self,
        SEL a2,
        int a3,
        char *a4,
        unsigned __int64 a5,
        unsigned __int64 *a6)
{
  __int64 v9; // x22
  shadowtls_hamc_s *hmac; // x24
  unsigned __int64 v12; // x25
  signed __int64 v13; // x0
  signed __int64 v14; // x3
  unsigned __int64 v15; // x0
  unsigned __int64 v16; // x24
  void *ssl_header; // x8
  int v18; // w2
  ssize_t v19; // x0
  ssize_t v20; // x0
  signed __int64 v21; // x21
  iovec v23; // [xsp+8h] [xbp-68h] BYREF
  char *v24; // [xsp+18h] [xbp-58h]
  unsigned __int64 v25; // [xsp+20h] [xbp-50h]

  v9 = *(_QWORD *)&a3;
  if ( -[GCDShadowTLSParser version](self, "version") == 3 )
  {
    hmac = self->hmac;
    v12 = *a6;
    if ( (hmac[2].var1.var0.data[10] & 8) != 0
      && !-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
    {
      LOBYTE(hmac[2].var1.var0.data[10]) &= ~8u;
      BYTE1(hmac[2].var1.var0.data[10]) = 0;
    }
    if ( self->handshake_state != 2 )
      return -[GCDShadowTLSParser handshake3:buffer:length:processed:](
               self,
               "handshake3:buffer:length:processed:",
               v9,
               a4,
               a5,
               a6);
    v13 = -[GCDShadowTLSParser read3:buffer:length:processed:](self, "read3:buffer:length:processed:", v9, a4, a5, a6);
    if ( (hmac[2].var1.var0.data[10] & 0x40) != 0 )
    {
      LOBYTE(hmac[2].var1.var0.data[10]) &= ~0x40u;
      v23.iov_base = (void *)(v12 - *a6);
      if ( v23.iov_base )
      {
        v14 = -[GCDShadowTLSParser read3:buffer:length:processed:](
                self,
                "read3:buffer:length:processed:",
                v9,
                a4,
                a5,
                &v23);
        *a6 += (unsigned __int64)v23.iov_base;
      }
      else
      {
        *__error() = 35;
        return -1;
      }
      return v14;
    }
    return v13;
  }
  *a6 = 0;
  if ( self->handshake_state == 2 )
  {
    v15 = -[GCDShadowTLSParser pendingLenth](self, "pendingLenth");
    v16 = v15;
    if ( v15 )
    {
      ssl_header = self->ssl_header;
      v24 = a4;
      v25 = a5;
      v18 = 2;
      a5 = v15;
    }
    else
    {
      v18 = 1;
      ssl_header = a4;
    }
    v23.iov_base = ssl_header;
    v23.iov_len = a5;
    v20 = readv(v9, &v23, v18);
    v14 = v20;
    if ( v20 < 1 )
      return v14;
    *a6 = v20;
    v21 = v20 - v16;
    if ( v20 <= v16 )
    {
      -[GCDShadowTLSParser parse:length:inRead:](self, "parse:length:inRead:", self->ssl_header, v20, 1);
      return 0;
    }
    if ( v16 )
    {
      -[GCDShadowTLSParser parse:length:inRead:](self, "parse:length:inRead:", self->ssl_header, v16, 1);
      v14 = v21;
    }
    return -[GCDShadowTLSParser parse:length:inRead:](self, "parse:length:inRead:", a4, v14, 1);
  }
  v19 = read(v9, a4, a5);
  v14 = v19;
  if ( v19 >= 1 )
  {
    *a6 = v19;
    return -[GCDShadowTLSParser parse:length:inRead:](self, "parse:length:inRead:", a4, v14, 1);
  }
  return v14;
}
