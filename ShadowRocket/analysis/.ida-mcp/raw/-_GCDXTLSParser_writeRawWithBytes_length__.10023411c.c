// -[GCDXTLSParser writeRawWithBytes:length:] @ 0x10023411c
signed __int64 __cdecl -[GCDXTLSParser writeRawWithBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  ssl_record_context_s *writer; // x8
  unsigned __int64 v6; // x11
  unsigned __int64 v7; // x9
  const char *v8; // x10
  unsigned __int8 var3; // w13
  unsigned int v10; // w14
  unsigned __int16 v11; // w13
  unsigned __int64 v12; // x11
  unsigned __int64 v13; // x12

  v4 = a4;
  writer = self->_writer;
  v6 = *(unsigned __int16 *)((char *)&writer->var6 + 1);
  v7 = a4;
  v8 = a3;
  if ( *(unsigned __int16 *)((char *)&writer->var6 + 1) )
  {
    v7 = a4 - v6;
    if ( a4 <= v6 )
    {
      *(unsigned __int16 *)((char *)&writer->var6 + 1) = v6 - a4;
      return v4;
    }
    v8 = &a3[v6];
    *(unsigned __int16 *)((char *)&writer->var6 + 1) = 0;
  }
  if ( !v7 )
  {
LABEL_35:
    if ( writer->var0 == 21 )
      return -(__int64)a4;
    return v4;
  }
  var3 = writer->var3;
  while ( 1 )
  {
    v10 = *(unsigned __int8 *)v8;
    if ( var3 > 2u )
      break;
    switch ( var3 )
    {
      case 0u:
        if ( v10 - 24 < 0xFFFFFFFC )
          goto LABEL_39;
        if ( v10 == 23 )
          ++*(unsigned __int16 *)((char *)&writer->var5 + 1);
        *(_WORD *)&writer->var1 = 0;
        writer->var0 = v10;
        var3 = 1;
        goto LABEL_23;
      case 1u:
        if ( v10 != 3 )
        {
LABEL_39:
          -[GCDXTLSParser cleanup](self, "cleanup");
          return v4;
        }
        writer->var1 = 3;
        var3 = 2;
        goto LABEL_23;
      case 2u:
        if ( v10 > 4 )
          goto LABEL_39;
        writer->var2 = v10;
        var3 = 3;
        goto LABEL_23;
    }
LABEL_24:
    if ( !v7 )
      goto LABEL_35;
  }
  if ( var3 == 3 )
  {
    *(_WORD *)(&writer->var4 + 1) = (_WORD)v10 << 8;
    var3 = 4;
LABEL_23:
    writer->var3 = var3;
    ++v8;
    --v7;
    goto LABEL_24;
  }
  if ( var3 == 4 )
  {
    v11 = *(_WORD *)(&writer->var4 + 1) | v10;
    *(_WORD *)(&writer->var4 + 1) = v11;
    if ( v11 > 0x4100u )
      goto LABEL_39;
    var3 = 6;
    goto LABEL_23;
  }
  if ( var3 != 6 )
    goto LABEL_24;
  v12 = *(unsigned __int16 *)(&writer->var4 + 1);
  if ( v7 >= v12 )
    v13 = *(unsigned __int16 *)(&writer->var4 + 1);
  else
    v13 = v7;
  *(_WORD *)(&writer->var4 + 1) = v12 - v13;
  if ( (_DWORD)v12 == (_DWORD)v13 )
    writer->var3 = 0;
  if ( writer->var0 == 21 )
    return -(__int64)(v13 + v8 - a3);
  else
    return v13 + v8 - a3;
}
