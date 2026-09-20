// _tcp_bind_netif @ 0x1004431b8
__int64 __fastcall tcp_bind_netif(__int64 result, __int64 a2)
{
  char v2; // w8

  if ( a2 )
    v2 = *(_BYTE *)(a2 + 214) + 1;
  else
    v2 = 0;
  *(_BYTE *)(result + 48) = v2;
  return result;
}
