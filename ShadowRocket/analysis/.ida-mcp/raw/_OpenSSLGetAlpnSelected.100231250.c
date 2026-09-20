// _OpenSSLGetAlpnSelected @ 0x100231250
__int64 __fastcall OpenSSLGetAlpnSelected(__int64 *a1, __int64 a2, __int64 a3)
{
  __int64 result; // x0
  __int64 v5; // x8

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = 0xFFFFFFFFLL;
  if ( a3 && a2 )
  {
    v5 = *a1;
    if ( v5 )
    {
      sub_10035E8E4(v5);
      return 0;
    }
  }
  return result;
}
