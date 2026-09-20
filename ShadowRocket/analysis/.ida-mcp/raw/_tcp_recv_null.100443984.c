// _tcp_recv_null @ 0x100443984
__int64 __fastcall tcp_recv_null(__int64 a1, __int64 a2, __int64 a3, int a4)
{
  if ( !a2 )
    return (unsigned int)-16;
  if ( a3 )
  {
    tcp_recved(a2, *(unsigned __int16 *)(a3 + 16));
    pbuf_free(a3);
    return 0;
  }
  if ( a4 )
    return 0;
  if ( *(_DWORD *)(a2 + 72) != 1 )
    *(_WORD *)(a2 + 82) |= 0x10u;
  return sub_100442BC4(a2, 1);
}
