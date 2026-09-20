// _ssh_chachapoly_get_length @ 0x1003fede8
__int64 __fastcall ssh_chachapoly_get_length(
        __int64 a1,
        unsigned int a2,
        __int64 *a3,
        unsigned __int64 a4,
        _DWORD *a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        int a10,
        int a11)
{
  __int64 result; // x0
  int v14; // [xsp+Ch] [xbp-14h] BYREF

  v14 = 0;
  result = 0xFFFFFFFFLL;
  if ( a1 && a3 && a5 )
  {
    result = ssh_chachapoly_get_length_raw(a1, &v14, a2, a3, a4);
    if ( (_DWORD)result )
      return 0xFFFFFFFFLL;
    else
      *a5 = v14;
  }
  return result;
}
