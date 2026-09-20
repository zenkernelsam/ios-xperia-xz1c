// -[GCDShadowTLSParser readFrame:buffer:length:processed:] @ 0x100235fb4
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDShadowTLSParser readFrame:buffer:length:processed:](
        GCDShadowTLSParser *self,
        SEL a2,
        int a3,
        char *a4,
        unsigned __int64 a5,
        unsigned __int64 *a6)
{
  shadowtls_hamc_s *hmac; // x25
  unsigned __int64 v8; // x24
  unsigned __int64 v11; // x23
  unsigned __int64 v12; // x8
  size_t v13; // x2
  ssize_t v14; // x0
  unsigned __int64 v15; // x21
  unsigned __int8 v16; // w8
  unsigned int v17; // w21
  unsigned __int16 v18; // w0
  __int16 v19; // w8
  __int16 v20; // w10
  size_t v21; // x21
  unsigned __int64 v22; // x23
  ssize_t v23; // x0

  hmac = self->hmac;
  v8 = *a6;
  *a6 = 0;
  if ( (hmac[2].var1.var0.data[10] & 8) != 0 )
  {
    v15 = a5;
    if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes", *(_QWORD *)&a3) < a5 )
      v15 = -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes");
    memcpy(a4, -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"), v15);
    -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v15);
  }
  else
  {
    if ( self->handshake_state == 2 )
      v11 = 9;
    else
      v11 = 5;
    v12 = BYTE1(hmac[2].var1.var0.data[10]);
    v13 = v11 - v12;
    if ( v11 > v12 )
    {
      v14 = read(a3, &self->ssl_header[v12], v13);
      if ( !v14 )
        goto LABEL_22;
      v15 = v14;
      if ( v14 < 0 )
        return v15;
      *a6 += v14;
      v16 = BYTE1(hmac[2].var1.var0.data[10]) + v14;
      BYTE1(hmac[2].var1.var0.data[10]) = v16;
      if ( v11 > v16 )
        goto LABEL_22;
    }
    v17 = bswap32(*(unsigned __int16 *)&self->ssl_header[3]) >> 16;
    v18 = (unsigned __int16)-[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes", v13, a4, a5);
    v19 = v17 - v18;
    if ( v17 <= v18 )
      v19 = 0;
    v20 = v19 - 4;
    if ( (v19 & 0xFFFC) == 0 )
      v20 = 0;
    LOWORD(v21) = self->handshake_state == 2 ? v20 : v19;
    v22 = (unsigned __int16)v21;
    -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
      self->preBuffer,
      "ensureCapacityForWrite:",
      (unsigned __int16)v21);
    v21 = v8 >= (unsigned __int16)v21 ? (unsigned __int16)v21 : v8;
    v23 = read(a3, -[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), v21);
    if ( !v23 )
    {
LABEL_22:
      *__error() = 35;
      return -1;
    }
    v15 = v23;
    if ( (v23 & 0x8000000000000000LL) == 0 )
    {
      *a6 += v23;
      -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v23);
      if ( v15 >= v22 )
        return 0;
      goto LABEL_22;
    }
  }
  return v15;
}
