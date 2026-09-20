// _tailscale_client_reset_udp6_availability @ 0x1003a3538
__int64 __fastcall tailscale_client_reset_udp6_availability(__int64 result)
{
  if ( result )
    *(_BYTE *)(result + 542869) = 0;
  return result;
}
