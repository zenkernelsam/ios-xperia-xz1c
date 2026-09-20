// _ip4_addr_isbroadcast_u32 @ 0x10043dcc8
bool __fastcall ip4_addr_isbroadcast_u32(int a1, __int64 a2)
{
  int v3; // w8
  int v4; // w9

  if ( (unsigned int)(a1 + 1) < 2 )
    return 1;
  if ( (*(_BYTE *)(a2 + 211) & 2) == 0 )
    return 0;
  v3 = *(_DWORD *)(a2 + 8);
  if ( v3 == a1 )
    return 0;
  v4 = *(_DWORD *)(a2 + 32);
  return (v4 & (v3 ^ a1)) == 0 && (v4 | a1) == -1;
}
