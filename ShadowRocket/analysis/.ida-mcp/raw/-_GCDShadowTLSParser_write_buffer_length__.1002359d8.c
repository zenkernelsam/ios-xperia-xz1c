// -[GCDShadowTLSParser write:buffer:length:] @ 0x1002359d8
// local variable allocation has failed, the output may be wrong!
signed __int64 __cdecl -[GCDShadowTLSParser write:buffer:length:](
        GCDShadowTLSParser *self,
        SEL a2,
        int a3,
        const char *a4,
        unsigned __int64 a5)
{
  signed __int64 v5; // x19
  __int64 v7; // x21
  __int64 v9; // x8
  unsigned int v10; // w23
  unsigned __int64 v11; // x8
  __int16 v12; // w8
  signed __int64 v13; // x0
  signed __int64 v14; // x0
  unsigned __int16 v15; // w8
  unsigned __int8 *v16; // x24
  __int64 pending_write; // x8
  __int64 v18; // x9
  __int64 v19; // x11
  shadowtls_hamc_s *hmac; // x23
  const char **v21; // x8
  __int64 v22; // x0
  unsigned __int64 v23; // x8
  signed __int64 v24; // x8
  signed __int64 pending_parse; // x8
  _QWORD v27[6]; // [xsp+8h] [xbp-68h] BYREF

  v5 = a5;
  v7 = *(_QWORD *)&a3;
  if ( self->handshake_state != 2 )
  {
    v11 = *(unsigned __int16 *)&self->ssl_in_change_cipher_spec;
    if ( a5 <= v11 )
    {
      v12 = v11 - a5;
    }
    else
    {
      -[GCDShadowTLSParser parse:length:inRead:](self, "parse:length:inRead:", &a4[v11], a5 - v11, 0);
      v12 = 0;
    }
    *(_WORD *)&self->ssl_in_change_cipher_spec = v12;
    if ( !self->ssl_record.mac[18] )
    {
      v13 = -[GCDAsyncSocket socket_write:buffer:length:](self->_socket, "socket_write:buffer:length:", v7, a4, v5);
      *(_WORD *)&self->ssl_in_change_cipher_spec += v5 - (v13 & ~(unsigned __int16)(v13 >> 63));
      return v13;
    }
    return v5;
  }
  if ( self->pending_write )
    goto LABEL_3;
  if ( !self->pending_parse )
  {
    if ( a5 >= 0x4000 )
      v5 = 0x4000;
    self->pending_parse = v5;
    if ( -[GCDShadowTLSParser version](self, "version") == 3 )
    {
      hmac = self->hmac;
      CC_SHA1_Update((CC_SHA1_CTX *)&hmac->var2, a4, v5);
      hmac_sha1_sum((_DWORD)hmac + 164, (unsigned __int8 *)&self->ssl_record.length);
      CC_SHA1_Update((CC_SHA1_CTX *)&hmac->var2, &self->ssl_record.length, 4u);
      self->pending_write = 9;
      self->ssl_record.version = bswap32(v5 + 4) >> 16;
    }
    else if ( self->hmac_sent )
    {
      self->ssl_record.version = bswap32(v5) >> 16;
      self->pending_write = 5;
    }
    else
    {
      self->pending_write = 13;
      self->ssl_record.version = bswap32(v5 + 8) >> 16;
      hmac_sha1_sum((int)&self->hmac->var1, (unsigned __int8 *)&self->ssl_record.length);
    }
LABEL_3:
    v9 = self->ssl_record.mac[18];
    if ( self->ssl_record.mac[18] )
    {
      v27[0] = (char *)&unk_1005C94B8 - v9 + 6;
      v27[1] = v9;
      v10 = 1;
    }
    else
    {
      v10 = 0;
    }
    if ( self->pending_write )
    {
      v16 = &self->ssl_header[9];
      if ( -[GCDShadowTLSParser version](self, "version") == 3 )
      {
        pending_write = self->pending_write;
        v18 = v10;
        v27[2 * v10] = &v16[-pending_write + 9];
      }
      else
      {
        pending_write = self->pending_write;
        v18 = v10;
        if ( self->hmac_sent )
          v19 = (__int64)&v16[-pending_write + 5];
        else
          v19 = (__int64)&v16[-pending_write + 13];
        v27[2 * v10] = v19;
      }
      v27[2 * v18 + 1] = pending_write;
      ++v10;
    }
    v21 = (const char **)&v27[2 * v10];
    *v21 = a4;
    v21[1] = (const char *)v5;
    v22 = -[GCDAsyncSocket socket_writev:iovec:iovcnt:](self->_socket, "socket_writev:iovec:iovcnt:", v7, v27, v10 + 1);
    v5 = v22;
    if ( v22 >= 1 )
    {
      v23 = self->ssl_record.mac[18];
      if ( self->ssl_record.mac[18] )
      {
        if ( v22 < v23 )
        {
          self->ssl_record.mac[18] = v23 - v22;
LABEL_40:
          *__error() = 35;
          return -1;
        }
        self->ssl_record.mac[18] = 0;
        v5 = v22 - v23;
        if ( v22 == v23 )
          goto LABEL_40;
      }
      v24 = self->pending_write;
      if ( self->pending_write )
      {
        if ( v5 < v24 )
        {
          self->pending_write = v24 - v5;
          goto LABEL_40;
        }
        self->pending_write = 0;
        self->hmac_sent = 1;
        v5 -= v24;
      }
      if ( !v5 )
        goto LABEL_40;
      pending_parse = self->pending_parse;
      if ( v5 >= pending_parse )
        v15 = 0;
      else
        v15 = pending_parse - v5;
      goto LABEL_39;
    }
    return v5;
  }
  v14 = -[GCDAsyncSocket socket_write:buffer:length:](self->_socket, "socket_write:buffer:length:", *(_QWORD *)&a3, a4);
  v5 = v14;
  if ( (v14 & 0x8000000000000000LL) == 0 )
  {
    v15 = self->pending_parse - v14;
LABEL_39:
    self->pending_parse = v15;
  }
  return v5;
}
