// _tailscale_client_take_advertised_endpoints_changed @ 0x1003a78bc
__int64 __fastcall tailscale_client_take_advertised_endpoints_changed(__int64 a1)
{
  char v1; // w8

  if ( a1 )
  {
    v1 = *(_BYTE *)(a1 + 538604);
    *(_BYTE *)(a1 + 538604) = 0;
  }
  else
  {
    v1 = 0;
  }
  return v1 & 1;
}
