// _pbuf_take @ 0x1004424d8
__int64 __fastcall pbuf_take(__int64 **a1, __int64 a2, unsigned int a3)
{
  char v3; // w8
  __int64 **v5; // x20
  __int64 v6; // x22
  unsigned __int64 v7; // x23
  size_t v8; // x21

  v3 = -16;
  if ( a1 && a2 )
  {
    v5 = a1;
    if ( *((unsigned __int16 *)a1 + 8) >= a3 )
    {
      if ( a3 )
      {
        v6 = 0;
        v7 = a3;
        do
        {
          if ( v7 >= *((unsigned __int16 *)v5 + 9) )
            v8 = *((unsigned __int16 *)v5 + 9);
          else
            v8 = v7;
          memcpy(v5[1], (const void *)(a2 + v6), v8);
          v6 += v8;
          v5 = (__int64 **)*v5;
          v7 -= v8;
        }
        while ( v7 );
      }
      return 0;
    }
    else
    {
      return (unsigned int)-1;
    }
  }
  return (unsigned int)v3;
}
