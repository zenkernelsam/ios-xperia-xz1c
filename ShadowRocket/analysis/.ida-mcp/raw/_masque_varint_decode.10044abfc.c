// _masque_varint_decode @ 0x10044abfc
unsigned __int64 __fastcall masque_varint_decode(_BYTE *a1, unsigned __int64 a2, unsigned __int64 *a3)
{
  unsigned __int64 result; // x0
  unsigned int v5; // w10
  unsigned __int64 v6; // x9
  __int64 v7; // x10
  __int64 v8; // x10
  unsigned __int8 *v9; // x8
  unsigned int v10; // t1

  result = 0;
  if ( a1 && a2 && a3 )
  {
    v5 = (unsigned __int8)*a1;
    result = 1LL << (*a1 >> 6);
    if ( result <= a2 )
    {
      v6 = v5 & 0x3F;
      if ( v5 >= 0x40 )
      {
        v7 = 2;
        if ( result > 2 )
          v7 = 1LL << (*a1 >> 6);
        v8 = v7 - 1;
        v9 = a1 + 1;
        do
        {
          v10 = *v9++;
          v6 = v10 | (v6 << 8);
          --v8;
        }
        while ( v8 );
      }
      *a3 = v6;
    }
    else
    {
      return 0;
    }
  }
  return result;
}
