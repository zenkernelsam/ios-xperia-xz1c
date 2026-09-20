// _tcp_update_rcv_ann_wnd @ 0x100443358
__int64 __fastcall tcp_update_rcv_ann_wnd(__int64 a1)
{
  int v1; // w10
  int v2; // w9
  int v3; // w11
  int v4; // w8
  unsigned int v5; // w12
  __int64 v6; // x8
  __int16 v7; // w9

  v1 = *(_DWORD *)(a1 + 92);
  v2 = *(unsigned __int16 *)(a1 + 96);
  v3 = v1 + v2;
  v4 = *(_DWORD *)(a1 + 100);
  v5 = *(unsigned __int16 *)(a1 + 106);
  if ( v5 >= 0x7FFF )
    v5 = 0x7FFF;
  if ( (int)(v3 - v4 - v5) < 0 )
  {
    v7 = v4 - v1;
    if ( v4 - v1 < 0 )
    {
      v6 = 0;
      *(_WORD *)(a1 + 98) = 0;
    }
    else
    {
      v6 = 0;
      *(_WORD *)(a1 + 98) = v7;
    }
  }
  else
  {
    *(_WORD *)(a1 + 98) = v2;
    return (unsigned int)(v3 - v4);
  }
  return v6;
}
