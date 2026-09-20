// -[GCDXTLSParser readRawWithBytes:length:] @ 0x100234294
signed __int64 __cdecl -[GCDXTLSParser readRawWithBytes:length:](
        GCDXTLSParser *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4)
{
  ssl_record_context_s *reader; // x8
  unsigned __int64 v6; // x10
  unsigned __int64 v7; // x9
  unsigned __int8 var3; // w14
  unsigned int v9; // w15
  unsigned __int64 v10; // x14
  unsigned __int64 v11; // x15
  int v12; // w14
  unsigned __int16 v13; // w14

  reader = self->_reader;
  v6 = *(unsigned __int16 *)((char *)&reader->var6 + 1);
  if ( *(unsigned __int16 *)((char *)&reader->var6 + 1) )
  {
    v7 = a4 - v6;
    if ( a4 > v6 )
    {
      a3 += v6;
      *(unsigned __int16 *)((char *)&reader->var6 + 1) = 0;
      if ( !v7 )
        return a4;
      goto LABEL_6;
    }
    *(unsigned __int16 *)((char *)&reader->var6 + 1) = v6 - a4;
  }
  else
  {
    v7 = a4;
    if ( a4 )
    {
LABEL_6:
      var3 = reader->var3;
      do
      {
        v9 = (unsigned __int8)*a3;
        if ( var3 > 2u )
        {
          if ( var3 == 3 )
          {
            *(_WORD *)(&reader->var4 + 1) = (_WORD)v9 << 8;
            var3 = 4;
          }
          else
          {
            if ( var3 != 4 )
            {
              if ( var3 == 6 )
              {
                v10 = *(unsigned __int16 *)(&reader->var4 + 1);
                if ( v7 >= v10 )
                  v11 = *(unsigned __int16 *)(&reader->var4 + 1);
                else
                  v11 = v7;
                v7 -= v11;
                a3 += v11;
                v12 = v10 - v11;
                *(_WORD *)(&reader->var4 + 1) = v12;
                if ( v12 )
                {
                  var3 = 6;
                }
                else
                {
                  if ( !v7 && reader->var4 == 1 && *(unsigned __int16 *)&reader[1].var3 <= 1u )
                  {
                    ++*(unsigned __int16 *)((char *)&reader->var5 + 1);
                    reader->var4 = 2;
                  }
                  var3 = 0;
                  reader->var3 = 0;
                }
              }
              continue;
            }
            v13 = *(_WORD *)(&reader->var4 + 1) | v9;
            *(_WORD *)(&reader->var4 + 1) = v13;
            if ( v13 > 0x4100u )
            {
LABEL_39:
              -[GCDXTLSParser cleanup](self, "cleanup");
              return a4;
            }
            var3 = 6;
          }
          goto LABEL_34;
        }
        if ( var3 )
        {
          if ( var3 == 1 )
          {
            if ( v9 != 3 )
              goto LABEL_39;
            reader->var1 = 3;
            var3 = 2;
            goto LABEL_34;
          }
          if ( var3 == 2 )
          {
            if ( v9 > 4 )
              goto LABEL_39;
            reader->var2 = v9;
            var3 = 3;
LABEL_34:
            reader->var3 = var3;
            ++a3;
            --v7;
          }
        }
        else
        {
          if ( v9 - 24 < 0xFFFFFFFC )
            goto LABEL_39;
          ++*(_WORD *)&reader[1].var3;
          if ( v9 != 23 )
            reader->var4 = 0;
          *(_WORD *)&reader->var2 = 256;
          reader->var1 = 0;
          ++a3;
          --v7;
          var3 = 1;
          reader->var0 = v9;
        }
      }
      while ( v7 );
    }
  }
  return a4;
}
