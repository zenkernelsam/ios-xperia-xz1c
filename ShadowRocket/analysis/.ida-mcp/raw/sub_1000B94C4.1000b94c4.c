// sub_1000B94C4 @ 0x1000b94c4
__int64 __fastcall sub_1000B94C4(__int64 a1)
{
  int v1; // w8

  if ( !a1 || !*(_WORD *)(a1 + 18) )
    return 4294967280LL;
  v1 = **(unsigned __int8 **)(a1 + 8) >> 4;
  if ( v1 != 6 )
  {
    if ( v1 == 4 )
      return ip4_input();
    return 4294967280LL;
  }
  return ip6_input();
}
