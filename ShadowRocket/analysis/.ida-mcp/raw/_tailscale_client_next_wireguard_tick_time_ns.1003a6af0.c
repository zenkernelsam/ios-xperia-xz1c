// _tailscale_client_next_wireguard_tick_time_ns @ 0x1003a6af0
__int64 __fastcall tailscale_client_next_wireguard_tick_time_ns(__int64 a1)
{
  _QWORD *v1; // x8
  int v2; // w9
  __int64 v3; // x20
  _QWORD *v4; // x21
  unsigned __int64 v5; // x19
  unsigned __int64 tick_time_ns; // x0

  if ( a1 )
  {
    v1 = (_QWORD *)(a1 + 527768);
    v2 = *(_DWORD *)(a1 + 535560);
    if ( v2 >= 1 )
    {
      if ( (unsigned int)v2 >= 0x40 )
        v3 = 64;
      else
        v3 = (unsigned int)v2;
      v4 = (_QWORD *)(a1 + 527888);
      v5 = -1;
      do
      {
        if ( *((_BYTE *)v4 - 8) == 1 && *v4 )
        {
          tick_time_ns = wireguard_next_tick_time_ns(*v4);
          if ( v5 >= tick_time_ns )
            v5 = tick_time_ns;
          if ( !v5 )
            break;
        }
        v4 += 15;
        --v3;
      }
      while ( v3 );
      return v5;
    }
    if ( *v1 )
      return wireguard_next_tick_time_ns(*v1);
  }
  return -1;
}
