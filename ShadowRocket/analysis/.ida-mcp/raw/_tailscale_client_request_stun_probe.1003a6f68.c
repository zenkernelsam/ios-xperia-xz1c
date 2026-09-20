// _tailscale_client_request_stun_probe @ 0x1003a6f68
__int64 __fastcall tailscale_client_request_stun_probe(__int64 result)
{
  if ( result )
  {
    if ( (*(_BYTE *)(result + 542871) & 1) == 0 )
      *(_BYTE *)(result + 538606) = 1;
  }
  return result;
}
