// -[GCDXTLSParser preWriteBytes:length:] @ 0x100233fc4
signed __int64 __cdecl -[GCDXTLSParser preWriteBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  ssl_record_context_s *writer; // x8
  int v7; // w12
  unsigned __int64 v8; // x11
  unsigned int v9; // w13
  unsigned __int64 v10; // x12
  unsigned __int64 v11; // x13
  unsigned __int16 v12; // w12

  if ( self->_version == 1 )
  {
    writer = self->_writer;
    if ( writer && a4 != 0 )
    {
      LOBYTE(v7) = writer[1].var2;
      v8 = a4;
      while ( 1 )
      {
        v9 = *(unsigned __int8 *)a3;
        if ( (unsigned __int8)v7 > 2u )
        {
          if ( (unsigned __int8)v7 == 3 )
          {
            *(_WORD *)(&writer[1].var4 + 1) = (_WORD)v9 << 8;
            LOBYTE(v7) = 4;
          }
          else
          {
            if ( (unsigned __int8)v7 != 4 )
            {
              if ( (unsigned __int8)v7 == 6 )
              {
                v10 = *(unsigned __int16 *)(&writer[1].var4 + 1);
                if ( v8 >= v10 )
                  v11 = *(unsigned __int16 *)(&writer[1].var4 + 1);
                else
                  v11 = v8;
                v8 -= v11;
                a3 += v11;
                v7 = v10 - v11;
                *(_WORD *)(&writer[1].var4 + 1) = v7;
                if ( v7 )
                  LOBYTE(v7) = 6;
                else
                  writer[1].var2 = 0;
              }
              goto LABEL_32;
            }
            v12 = *(_WORD *)(&writer[1].var4 + 1) | v9;
            *(_WORD *)(&writer[1].var4 + 1) = v12;
            if ( v12 > 0x4100u )
            {
LABEL_35:
              -[GCDXTLSParser cleanup](self, "cleanup");
              return a4;
            }
            LOBYTE(v7) = 6;
          }
          goto LABEL_31;
        }
        if ( !(_BYTE)v7 )
          break;
        if ( (unsigned __int8)v7 == 1 )
        {
          if ( v9 != 3 )
            goto LABEL_35;
          writer[1].var0 = 3;
          LOBYTE(v7) = 2;
          goto LABEL_31;
        }
        if ( (unsigned __int8)v7 == 2 )
        {
          if ( v9 > 4 )
            goto LABEL_35;
          writer[1].var1 = v9;
          LOBYTE(v7) = 3;
LABEL_31:
          writer[1].var2 = v7;
          ++a3;
          --v8;
        }
LABEL_32:
        if ( !v8 )
          return a4;
      }
      if ( v9 - 24 < 0xFFFFFFFC )
        goto LABEL_35;
      if ( v9 == 23 && writer->var0 == 23 )
        ++*(unsigned __int16 *)((char *)&writer->var5 + 1);
      HIBYTE(writer->var7) = v9;
      LOBYTE(v7) = 1;
      goto LABEL_31;
    }
  }
  return a4;
}
