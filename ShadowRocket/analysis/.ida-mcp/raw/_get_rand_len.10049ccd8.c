// _get_rand_len @ 0x10049ccd8
__int64 __fastcall get_rand_len(int a1, int a2, __int64 a3, __int64 a4)
{
  __int16 v6; // w0

  if ( a1 > 1300 || *(int *)(a3 + 76) > 1300 || *(_DWORD *)(a4 + 64) <= a2 )
    return 0;
  if ( a1 >= 1101 )
    return xorshift128plus() & 0x7F;
  if ( a1 >= 901 )
    return (unsigned __int8)xorshift128plus();
  v6 = xorshift128plus();
  if ( a1 >= 401 )
    return v6 & 0x1FF;
  else
    return v6 & 0x3FF;
}
