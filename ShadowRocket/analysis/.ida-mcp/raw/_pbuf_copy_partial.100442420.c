// _pbuf_copy_partial @ 0x100442420
__int64 __fastcall pbuf_copy_partial(__int64 **a1, __int64 a2, int a3, unsigned __int16 a4)
{
  unsigned __int16 v4; // w23
  unsigned __int16 v6; // w19
  __int64 **v7; // x21
  int v8; // w24
  unsigned int v9; // w8
  unsigned int v10; // w8
  size_t v11; // x22
  bool v12; // zf

  v4 = 0;
  if ( a1 )
  {
    if ( a2 )
    {
      v6 = a3;
      if ( a3 )
      {
        v7 = a1;
        v4 = 0;
        v8 = 0;
        do
        {
          v9 = *((unsigned __int16 *)v7 + 9);
          if ( a4 && v9 <= a4 )
          {
            a4 -= v9;
          }
          else
          {
            v10 = (unsigned __int16)(v9 - a4);
            if ( v10 >= v6 )
              v11 = v6;
            else
              v11 = v10;
            memcpy((void *)(a2 + (unsigned __int16)v8), (char *)v7[1] + a4, v11);
            a4 = 0;
            v4 += v11;
            v8 += v11;
            v6 -= v11;
          }
          v7 = (__int64 **)*v7;
          if ( v6 )
            v12 = v7 == 0;
          else
            v12 = 1;
        }
        while ( !v12 );
      }
    }
  }
  return v4;
}
