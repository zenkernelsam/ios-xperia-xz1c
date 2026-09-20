// -[GCDXTLSParser preReadBytes:length:] @ 0x100233e68
signed __int64 __cdecl -[GCDXTLSParser preReadBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4)
{
  ssl_record_context_s *reader; // x8
  int v7; // w13
  unsigned __int64 v8; // x12
  unsigned int v9; // w14
  unsigned __int64 v10; // x13
  unsigned __int64 v11; // x14
  unsigned __int16 v12; // w13

  if ( self->_version == 1 )
  {
    reader = self->_reader;
    if ( reader && a4 != 0 )
    {
      LOBYTE(v7) = reader[1].var2;
      v8 = a4;
      while ( 1 )
      {
        v9 = (unsigned __int8)*a3;
        if ( (unsigned __int8)v7 > 2u )
        {
          if ( (unsigned __int8)v7 == 3 )
          {
            *(_WORD *)(&reader[1].var4 + 1) = (_WORD)v9 << 8;
            LOBYTE(v7) = 4;
          }
          else
          {
            if ( (unsigned __int8)v7 != 4 )
            {
              if ( (unsigned __int8)v7 == 6 )
              {
                v10 = *(unsigned __int16 *)(&reader[1].var4 + 1);
                if ( v8 >= v10 )
                  v11 = *(unsigned __int16 *)(&reader[1].var4 + 1);
                else
                  v11 = v8;
                v8 -= v11;
                a3 += v11;
                v7 = v10 - v11;
                *(_WORD *)(&reader[1].var4 + 1) = v7;
                if ( v7 )
                  LOBYTE(v7) = 6;
                else
                  reader[1].var2 = 0;
              }
              goto LABEL_33;
            }
            v12 = *(_WORD *)(&reader[1].var4 + 1) | v9;
            *(_WORD *)(&reader[1].var4 + 1) = v12;
            if ( v12 > 0x4100u )
            {
LABEL_36:
              -[GCDXTLSParser cleanup](self, "cleanup");
              return a4;
            }
            if ( HIBYTE(reader->var7) == 23 )
              reader->var4 = 1;
            LOBYTE(v7) = 6;
          }
          goto LABEL_32;
        }
        if ( !(_BYTE)v7 )
          break;
        if ( (unsigned __int8)v7 == 1 )
        {
          if ( v9 != 3 )
            goto LABEL_36;
          reader[1].var0 = 3;
          LOBYTE(v7) = 2;
          goto LABEL_32;
        }
        if ( (unsigned __int8)v7 == 2 )
        {
          if ( v9 > 4 )
            goto LABEL_36;
          reader[1].var1 = v9;
          LOBYTE(v7) = 3;
LABEL_32:
          reader[1].var2 = v7;
          ++a3;
          --v8;
        }
LABEL_33:
        if ( !v8 )
          return a4;
      }
      if ( v9 - 24 < 0xFFFFFFFC )
        goto LABEL_36;
      reader->var4 = 0;
      if ( !*(_WORD *)(&reader->var4 + 1) )
        *(_WORD *)&reader[1].var3 = 0;
      HIBYTE(reader->var7) = v9;
      LOBYTE(v7) = 1;
      goto LABEL_32;
    }
  }
  return a4;
}
