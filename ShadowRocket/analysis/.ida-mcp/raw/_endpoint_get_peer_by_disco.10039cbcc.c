// _endpoint_get_peer_by_disco @ 0x10039cbcc
__int64 __fastcall endpoint_get_peer_by_disco(__int64 a1, _QWORD *a2)
{
  __int64 v2; // x2
  unsigned __int64 v3; // x9
  unsigned __int64 v4; // x8
  bool v5; // zf
  bool v6; // zf

  v2 = 0;
  if ( a1 && a2 )
  {
    LODWORD(v3) = *(_DWORD *)(a1 + 263680);
    if ( (int)v3 < 1 )
    {
      return 0;
    }
    else
    {
      v4 = 0;
      if ( (unsigned int)v3 >= 0x40 )
        v3 = 64;
      else
        v3 = (unsigned int)v3;
      while ( 1 )
      {
        v5 = *(_QWORD *)(a1 + 32) == *a2 && *(_QWORD *)(a1 + 40) == a2[1];
        v6 = v5 && *(_QWORD *)(a1 + 48) == a2[2];
        if ( v6 && *(_QWORD *)(a1 + 56) == a2[3] )
          break;
        ++v4;
        a1 += 4120;
        if ( v4 >= v3 )
          return 0;
      }
      return a1;
    }
  }
  return v2;
}
