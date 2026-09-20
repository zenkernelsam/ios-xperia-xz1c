// _tailscale_client_has_wireguard_session @ 0x1003a6db8 size=0xbc
__int64 __fastcall tailscale_client_has_wireguard_session(__int64 result)
{
  __int64 v1; // x19
  __int64 *v2; // x20
  int v3; // w8
  unsigned __int64 v4; // x22
  unsigned __int64 v5; // x23
  _QWORD *v6; // x24

  if ( result )
  {
    v1 = result;
    v2 = (__int64 *)(result + 527768);
    v3 = *(_DWORD *)(result + 535560);
    if ( v3 < 1 )
    {
LABEL_12:
      if ( v3 )
      {
        return 0;
      }
      else
      {
        result = *v2;
        if ( *v2 )
          return wireguard_has_session();
      }
    }
    else
    {
      v4 = 0;
      if ( (unsigned int)v3 >= 0x40 )
        v5 = 64;
      else
        v5 = (unsigned int)v3;
      v6 = (_QWORD *)(result + 527888);
      while ( *((_BYTE *)v6 - 8) != 1 || !*v6 || (wireguard_has_session() & 1) == 0 )
      {
        ++v4;
        v6 += 15;
        if ( v4 >= v5 )
        {
          v3 = *(_DWORD *)(v1 + 535560);
          goto LABEL_12;
        }
      }
      return 1;
    }
  }
  return result;
}