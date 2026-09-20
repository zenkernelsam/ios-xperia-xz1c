// _tcp_close @ 0x100442b98
__int64 __fastcall tcp_close(__int64 a1)
{
  if ( !a1 )
    return 4294967280LL;
  if ( *(_DWORD *)(a1 + 72) != 1 )
    *(_WORD *)(a1 + 82) |= 0x10u;
  return sub_100442BC4();
}
