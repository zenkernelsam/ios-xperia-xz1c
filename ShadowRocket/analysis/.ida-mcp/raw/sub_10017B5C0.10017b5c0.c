// sub_10017B5C0 @ 0x10017b5c0
__int64 __fastcall sub_10017B5C0(__int64 a1, __int64 a2)
{
  __int64 v2; // x9
  unsigned __int64 v3; // x8
  int v5; // w9
  int v6; // w9

  if ( a1 )
  {
    v2 = *(_QWORD *)(a1 + 16);
    v3 = *(unsigned __int8 *)(v2 + 112);
    if ( v3 >= 2 )
    {
      if ( dword_10055F6C0[v3] )
        return sub_10010FF98(a1, a2);
      v5 = *(_DWORD *)(v2 + 100);
      if ( v5 == 2 )
      {
        v6 = 32;
      }
      else if ( v5 == 3 )
      {
        v6 = (*(_DWORD *)(a1 + 160) & 0x3F) + 80;
      }
      else
      {
        v6 = 0;
      }
      if ( *(_BYTE *)(a1 + 25) )
        v6 += dword_10055F540[v3];
      a2 += v6;
    }
  }
  return a2;
}
