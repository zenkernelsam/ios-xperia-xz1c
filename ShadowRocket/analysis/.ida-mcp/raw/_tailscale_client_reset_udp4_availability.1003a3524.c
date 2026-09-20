// _tailscale_client_reset_udp4_availability @ 0x1003a3524
__int64 __fastcall tailscale_client_reset_udp4_availability(__int64 result)
{
  if ( result )
    *(_BYTE *)(result + 542868) = 0;
  return result;
}
