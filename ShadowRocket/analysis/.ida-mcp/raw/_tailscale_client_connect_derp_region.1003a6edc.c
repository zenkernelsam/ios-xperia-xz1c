// _tailscale_client_connect_derp_region @ 0x1003a6edc
__int64 __fastcall tailscale_client_connect_derp_region(__int64 a1, int a2)
{
  __int64 v2; // x8
  _BYTE *i; // x9

  LOBYTE(v2) = 0;
  if ( a1 && a2 )
  {
    sub_1003A4134();
    v2 = *(unsigned int *)(a1 + 527760);
    if ( (int)v2 < 1 )
    {
      LOBYTE(v2) = 0;
    }
    else
    {
      for ( i = (_BYTE *)(a1 + 65983); *(unsigned __int16 *)(i - 3) != a2; i += 65968 )
      {
        if ( !--v2 )
          return v2 & 1;
      }
      LOBYTE(v2) = *i;
    }
  }
  return v2 & 1;
}
