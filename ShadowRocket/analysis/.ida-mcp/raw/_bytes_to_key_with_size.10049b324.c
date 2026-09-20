// _bytes_to_key_with_size @ 0x10049b324
double __fastcall bytes_to_key_with_size(__int64 a1, __int64 a2, _OWORD *a3, unsigned __int64 a4)
{
  double result; // d0
  unsigned __int64 v9; // x24
  __int128 v10; // [xsp+8h] [xbp-B8h] BYREF
  __int64 v11; // [xsp+18h] [xbp-A8h] BYREF

  sub_1002D9D78(a1, a2, &v10);
  result = *(double *)&v10;
  *a3 = v10;
  if ( a4 >= 0x11 )
  {
    v9 = 16;
    do
    {
      __memcpy_chk(&v11, a1, a2, 112);
      sub_1002D9D78(&v10, a2 + 16, &v10);
      result = *(double *)&v10;
      a3[v9 / 0x10] = v10;
      v9 += 16LL;
    }
    while ( v9 < a4 );
  }
  return result;
}
