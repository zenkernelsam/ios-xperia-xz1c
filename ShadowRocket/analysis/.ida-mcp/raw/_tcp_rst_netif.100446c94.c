// _tcp_rst_netif @ 0x100446c94
__int64 __fastcall tcp_rst_netif(
        __int64 result,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  __int64 v9; // x21

  if ( result )
  {
    v9 = result;
    result = sub_100446BB4(a2, a3, a6, a7);
    if ( result )
      return sub_100446D00(0, result, a4, a5, v9);
  }
  return result;
}
