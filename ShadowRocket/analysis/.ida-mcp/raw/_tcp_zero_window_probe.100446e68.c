// _tcp_zero_window_probe @ 0x100446e68
__int64 __fastcall tcp_zero_window_probe(__int64 a1)
{
  __int64 v1; // x21
  int v3; // w8
  __int64 v4; // x8
  _BOOL4 v5; // w22
  __int64 v7; // x0
  __int64 v8; // x20
  __int64 v9; // x8
  unsigned int v11; // w8

  v1 = *(_QWORD *)(a1 + 168);
  if ( !v1 )
    return 0;
  v3 = *(unsigned __int8 *)(a1 + 254);
  if ( v3 != 255 )
    *(_BYTE *)(a1 + 254) = v3 + 1;
  v4 = *(_QWORD *)(v1 + 24);
  v5 = (*(_WORD *)(v4 + 12) & 0x100) != 0 && *(_WORD *)(v1 + 16) == 0;
  v7 = sub_100446DCC(a1, !v5, *(unsigned int *)(v4 + 4));
  if ( !v7 )
    return (unsigned int)-1;
  v8 = v7;
  v9 = *(_QWORD *)(v7 + 8);
  if ( v5 )
    *(_WORD *)(v9 + 12) = *(_WORD *)(v9 + 12) & 0xC0FF | 0x1100;
  else
    pbuf_copy_partial(*(__int64 ***)(v1 + 8), v9 + 20, 1, *(_WORD *)(*(_QWORD *)(v1 + 8) + 16LL) - *(_WORD *)(v1 + 16));
  v11 = bswap32(*(_DWORD *)(*(_QWORD *)(v1 + 24) + 4LL)) + 1;
  if ( (int)(*(_DWORD *)(a1 + 136) - v11) < 0 )
    *(_DWORD *)(a1 + 136) = v11;
  return sub_100446C24(a1, v8, a1, a1 + 24);
}
