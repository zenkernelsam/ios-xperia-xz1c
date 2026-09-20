// _tcp_keepalive @ 0x100446e14
__int64 __fastcall tcp_keepalive(__int64 a1)
{
  __int64 v2; // x0

  v2 = sub_100446DCC();
  if ( v2 )
    return sub_100446C24(a1, v2, a1, a1 + 24);
  else
    return 0xFFFFFFFFLL;
}
