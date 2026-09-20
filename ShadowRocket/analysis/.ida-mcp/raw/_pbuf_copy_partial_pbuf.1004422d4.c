// _pbuf_copy_partial_pbuf @ 0x1004422d4
__int64 __fastcall pbuf_copy_partial_pbuf(__int64 **a1, __int64 **a2, unsigned int a3, unsigned int a4)
{
  __int64 **v4; // x21
  char v5; // w8
  unsigned __int16 v6; // w19
  __int64 **v7; // x20
  unsigned __int64 v8; // x23
  __int64 v9; // x24
  unsigned __int64 v10; // x8
  size_t v11; // x22

  if ( a2 )
  {
    v4 = a1;
    v5 = -16;
    if ( a1 )
    {
      v6 = a3;
      v7 = a2;
      if ( *((unsigned __int16 *)a2 + 8) >= a3 )
      {
        if ( a4 + a3 <= *((unsigned __int16 *)a1 + 8) )
        {
          v8 = 0;
          v9 = a4;
          while ( 1 )
          {
            v10 = *((unsigned __int16 *)v4 + 9) - v9;
            if ( v10 >= *((unsigned __int16 *)v7 + 9) - v8 )
              v10 = *((unsigned __int16 *)v7 + 9) - v8;
            v11 = v10 >= v6 ? v6 : v10;
            memcpy((char *)v4[1] + v9, (char *)v7[1] + v8, v11);
            v8 += v11;
            v6 -= v11;
            if ( v8 >= *((unsigned __int16 *)v7 + 9) )
            {
              v8 = 0;
              v7 = (__int64 **)*v7;
              if ( !v7 )
              {
                if ( v6 )
                  break;
              }
            }
            v9 += v11;
            if ( v9 == *((unsigned __int16 *)v4 + 9) )
            {
              v9 = 0;
              v4 = (__int64 **)*v4;
              if ( !v4 )
              {
                if ( v6 )
                  break;
              }
            }
            if ( v7 && *((unsigned __int16 *)v7 + 9) == *((unsigned __int16 *)v7 + 8) && *v7
              || v4 && *((unsigned __int16 *)v4 + 9) == *((unsigned __int16 *)v4 + 8) && *v4 )
            {
              return (unsigned int)-6;
            }
            if ( !v6 )
              return 0;
          }
        }
        return (unsigned int)-16;
      }
    }
  }
  else
  {
    return (unsigned int)-16;
  }
  return (unsigned int)v5;
}
