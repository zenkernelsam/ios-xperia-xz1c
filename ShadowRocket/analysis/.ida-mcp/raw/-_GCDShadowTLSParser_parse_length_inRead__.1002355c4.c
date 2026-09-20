// -[GCDShadowTLSParser parse:length:inRead:] @ 0x1002355c4
signed __int64 __cdecl -[GCDShadowTLSParser parse:length:inRead:](
        GCDShadowTLSParser *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4,
        bool a5)
{
  _BOOL4 v5; // w22
  unsigned __int64 v6; // x27
  __int64 v9; // x8
  signed __int64 v10; // x25
  unsigned __int8 *v11; // x26
  unsigned __int64 v12; // x19
  char *v13; // x23
  int v14; // w8
  unsigned int v15; // w9
  unsigned __int64 v16; // x8
  size_t v17; // x24
  __int16 v18; // w8

  v5 = a5;
  v6 = a4;
  v9 = 164;
  if ( !a5 )
    v9 = 0;
  v10 = 0;
  if ( a4 )
  {
    v11 = &self->hmac->var0.var0 + v9;
    v12 = a4;
    v13 = a3;
    while ( 1 )
    {
      v14 = (unsigned __int8)*v13;
      v15 = *v11;
      if ( v15 > 2 )
        break;
      if ( !*v11 )
      {
        *v11 = 1;
        v11[1] = v14;
        if ( !v5 && v14 == 20 )
          self->ssl_record.mac[18] = 6;
        goto LABEL_31;
      }
      if ( v15 == 1 )
      {
        *v11 = 2;
        goto LABEL_31;
      }
      if ( v15 == 2 )
      {
        *v11 = 3;
LABEL_31:
        ++v13;
        if ( !--v12 )
          goto LABEL_32;
      }
      else
      {
LABEL_22:
        if ( !v12 )
          goto LABEL_32;
      }
    }
    switch ( v15 )
    {
      case 3u:
        *v11 = 4;
        v18 = (_WORD)v14 << 8;
LABEL_30:
        *((_WORD *)v11 + 1) = v18;
        goto LABEL_31;
      case 4u:
        *v11 = 6;
        v18 = *((_WORD *)v11 + 1) | v14;
        goto LABEL_30;
      case 6u:
        v16 = *((unsigned __int16 *)v11 + 1);
        if ( v12 >= v16 )
          v17 = *((unsigned __int16 *)v11 + 1);
        else
          v17 = v12;
        if ( v5 && self->handshake_state == 2 && v10 )
        {
          memmove(&a3[v10], v13, v17);
          LODWORD(v16) = *((unsigned __int16 *)v11 + 1);
        }
        v12 -= v17;
        v10 += v17;
        v13 += v17;
        *((_WORD *)v11 + 1) = v16 - v17;
        if ( (_DWORD)v16 == (unsigned __int16)v17 )
          *v11 = 0;
        break;
    }
    goto LABEL_22;
  }
LABEL_32:
  if ( v5 )
  {
    if ( -[GCDShadowTLSParser version](self, "version") == 2 && self->handshake_state != 2 )
      CC_SHA1_Update(&self->hmac->var1.var0, a3, v6);
    if ( self->handshake_state == 2 )
      return v10;
  }
  return v6;
}
