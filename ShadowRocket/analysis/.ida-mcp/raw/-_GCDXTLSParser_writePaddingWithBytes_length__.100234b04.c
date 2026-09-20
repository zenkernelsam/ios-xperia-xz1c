// -[GCDXTLSParser writePaddingWithBytes:length:] @ 0x100234b04
signed __int64 __cdecl -[GCDXTLSParser writePaddingWithBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x19
  ssl_record_context_s *writer; // x22
  unsigned __int64 var5_high; // x12
  unsigned __int64 v9; // x8
  __int64 var6_low; // x10
  const char *v11; // x11
  unsigned __int64 v12; // x8
  char var6_high; // w8
  int v14; // w14
  const char *v15; // x12
  unsigned __int64 v16; // x13
  unsigned int v17; // w15
  unsigned __int64 v18; // x14
  unsigned __int64 v19; // x15
  unsigned __int16 v20; // w14
  char v21; // w8

  v4 = a4;
  writer = self->_writer;
  var5_high = HIBYTE(writer[1].var5);
  if ( var5_high <= 0xF )
  {
    v9 = 16;
    if ( a4 < 0x10 )
      v9 = a4;
    var6_low = LOBYTE(writer[1].var6);
    if ( v9 >= var6_low + var5_high )
    {
      v11 = a3;
      do
      {
        if ( (_DWORD)var6_low )
        {
          self->_uuidBytes[(unsigned __int8)var5_high] = *v11;
          LOBYTE(var5_high) = HIBYTE(writer[1].var5) + 1;
          HIBYTE(writer[1].var5) = var5_high;
          LODWORD(var6_low) = LOBYTE(writer[1].var6);
        }
        else
        {
          LODWORD(var6_low) = 1;
          LOBYTE(writer[1].var6) = 1;
        }
        ++v11;
      }
      while ( v9 >= (unsigned int)var6_low + (unsigned __int64)(unsigned __int8)var5_high );
    }
  }
  v12 = *(unsigned __int16 *)((char *)&writer->var6 + 1);
  if ( *(unsigned __int16 *)((char *)&writer->var6 + 1) )
  {
    if ( v12 >= a4 )
    {
      *(unsigned __int16 *)((char *)&writer->var6 + 1) = v12 - a4;
    }
    else
    {
      *(unsigned __int16 *)((char *)&writer->var6 + 1) = 0;
      return v12;
    }
    return v4;
  }
  if ( -[GCDXTLSParser writePaddingData](self, "writePaddingData") )
    return 0;
  if ( self->_numberOfPacketToFilter )
    --self->_numberOfPacketToFilter;
  var6_high = HIBYTE(writer[1].var6);
  if ( (var6_high & 3) == 0 )
  {
    if ( !v4 )
    {
LABEL_52:
      if ( *(unsigned __int16 *)((char *)&writer->var5 + 1) > 1u )
        return v4;
      goto LABEL_60;
    }
    LOBYTE(v14) = writer->var3;
    v15 = a3;
    v16 = v4;
    while ( 1 )
    {
      while ( 1 )
      {
        v17 = *(unsigned __int8 *)v15;
        if ( (unsigned __int8)v14 > 2u )
          break;
        if ( !(_BYTE)v14 )
        {
          if ( v17 - 24 < 0xFFFFFFFC )
            goto LABEL_54;
          if ( v17 == 22 )
          {
            *(&writer[2].var4 + 1) = *(&writer[2].var4 + 1) & 0xF3 | 4;
          }
          else if ( (*(&writer[2].var4 + 1) & 0xC) == 0 )
          {
LABEL_54:
            if ( self->_version == 1 )
            {
              -[GCDXTLSParser cleanup](self, "cleanup");
              return v4;
            }
            if ( self->_numberOfPacketToFilter > 1u )
            {
              v21 = 0;
            }
            else
            {
              HIBYTE(writer[1].var6) = var6_high | 1;
              v21 = 1;
            }
            HIBYTE(writer[1].var7) = v21;
            *(_WORD *)&writer[2].var1 = v4;
LABEL_60:
            -[GCDXTLSParser writePaddingBufferWithBytes:](self, "writePaddingBufferWithBytes:", a3);
            return -(__int64)v4;
          }
          ++*(_WORD *)&writer[2].var1;
          writer->var0 = v17;
          LOBYTE(v14) = 1;
          goto LABEL_50;
        }
        if ( (unsigned __int8)v14 == 1 )
        {
          if ( v17 != 3 )
            goto LABEL_54;
          ++*(_WORD *)&writer[2].var1;
          writer->var1 = 3;
          LOBYTE(v14) = 2;
          goto LABEL_50;
        }
        if ( (unsigned __int8)v14 == 2 )
        {
          if ( v17 > 4 )
            goto LABEL_54;
          ++*(_WORD *)&writer[2].var1;
          writer->var2 = v17;
          *(_WORD *)&writer->var3 = 259;
          ++v15;
          --v16;
          LOBYTE(v14) = 3;
          if ( !v16 )
            goto LABEL_52;
        }
        else
        {
LABEL_46:
          if ( !v16 )
            goto LABEL_52;
        }
      }
      switch ( (unsigned __int8)v14 )
      {
        case 3u:
          ++*(_WORD *)&writer[2].var1;
          *(_WORD *)(&writer->var4 + 1) = (_WORD)v17 << 8;
          LOBYTE(v14) = 4;
LABEL_50:
          writer->var3 = v14;
          goto LABEL_51;
        case 4u:
          v20 = *(_WORD *)(&writer->var4 + 1) | v17;
          *(_WORD *)(&writer->var4 + 1) = v20;
          if ( v20 > 0x4100u )
            goto LABEL_54;
          LOBYTE(v14) = 6;
          writer->var3 = 6;
          ++*(_WORD *)&writer[2].var1;
LABEL_51:
          ++v15;
          if ( !--v16 )
            goto LABEL_52;
          break;
        case 6u:
          v18 = *(unsigned __int16 *)(&writer->var4 + 1);
          if ( v16 >= v18 )
            v19 = *(unsigned __int16 *)(&writer->var4 + 1);
          else
            v19 = v16;
          v15 += v19;
          v16 -= v19;
          *(_WORD *)&writer[2].var1 += v19;
          v14 = v18 - v19;
          *(_WORD *)(&writer->var4 + 1) = v14;
          if ( v14 )
          {
            LOBYTE(v14) = 6;
            goto LABEL_46;
          }
          writer->var3 = 0;
          if ( !v16 )
            goto LABEL_52;
          break;
        default:
          goto LABEL_46;
      }
    }
  }
  return v4;
}
