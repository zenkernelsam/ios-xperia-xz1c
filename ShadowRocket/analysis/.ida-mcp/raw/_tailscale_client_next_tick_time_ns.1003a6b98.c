// _tailscale_client_next_tick_time_ns @ 0x1003a6b98
unsigned __int64 __fastcall tailscale_client_next_tick_time_ns(__int64 a1)
{
  unsigned __int64 wireguard_tick_time_ns; // x20
  __int64 v3; // x8
  unsigned __int64 *v4; // x9
  unsigned __int64 v5; // x12
  unsigned __int64 result; // x0

  if ( !a1 )
    return -1;
  wireguard_tick_time_ns = tailscale_client_next_wireguard_tick_time_ns(a1);
  v3 = *(unsigned int *)(a1 + 527760);
  if ( (int)v3 >= 1 )
  {
    v4 = (unsigned __int64 *)(a1 + 65968);
    do
    {
      if ( wireguard_tick_time_ns >= *v4 )
        v5 = *v4;
      else
        v5 = wireguard_tick_time_ns;
      if ( *v4 )
        wireguard_tick_time_ns = v5;
      v4 += 8246;
      --v3;
    }
    while ( v3 );
  }
  result = magicsock_next_tick_time_ns(*(_QWORD *)a1);
  if ( wireguard_tick_time_ns < result )
    return wireguard_tick_time_ns;
  return result;
}
