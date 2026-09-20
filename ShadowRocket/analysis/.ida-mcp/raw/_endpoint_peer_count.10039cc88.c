// _endpoint_peer_count @ 0x10039cc88
__int64 __fastcall endpoint_peer_count(__int64 result)
{
  int v1; // w8
  unsigned int v2; // w9

  if ( result )
  {
    v1 = *(_DWORD *)(result + 263680);
    if ( (unsigned int)v1 >= 0x40 )
      v2 = 64;
    else
      v2 = *(_DWORD *)(result + 263680);
    if ( v1 <= 0 )
      return 0;
    else
      return v2;
  }
  return result;
}
