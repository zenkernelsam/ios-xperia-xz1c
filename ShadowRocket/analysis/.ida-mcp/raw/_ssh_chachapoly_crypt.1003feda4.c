// _ssh_chachapoly_crypt @ 0x1003feda4
__int64 __fastcall ssh_chachapoly_crypt(
        _DWORD *a1,
        unsigned int a2,
        __int64 *a3,
        unsigned __int64 a4,
        unsigned __int64 a5,
        __int64 a6)
{
  __int64 result; // x0

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 )
  {
    if ( (unsigned int)ssh_chachapoly_crypt_raw(a1, a2, a3, (unsigned int *)a3, a4, a5, a6) )
      return 0xFFFFFFFFLL;
    else
      return 0;
  }
  return result;
}
