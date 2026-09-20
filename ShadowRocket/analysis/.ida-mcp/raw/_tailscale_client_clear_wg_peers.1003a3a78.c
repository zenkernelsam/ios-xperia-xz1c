// _tailscale_client_clear_wg_peers @ 0x1003a3a78
double __fastcall tailscale_client_clear_wg_peers(__int64 a1)
{
  __int64 v2; // x20
  int v3; // w0
  __int64 v4; // x22
  void **v5; // x23
  double result; // d0

  if ( a1 )
  {
    v2 = a1 + 527768;
    v3 = sub_1003A366C(a1);
    if ( v3 >= 1 )
    {
      v4 = (unsigned int)v3;
      v5 = (void **)(v2 + 120);
      do
      {
        if ( *((_BYTE *)v5 - 8) == 1 )
        {
          if ( *v5 )
            tunnel_free(*v5);
        }
        v5 += 15;
        --v4;
      }
      while ( v4 );
    }
    bzero((void *)(a1 + 527880), 0x1E00u);
    *(_DWORD *)(a1 + 535560) = 0;
    *(_QWORD *)v2 = 0;
    *(_OWORD *)(a1 + 527776) = 0u;
    *(_OWORD *)(a1 + 527792) = 0u;
    *(_WORD *)(v2 + 40) = 0;
    return 0.0;
  }
  return result;
}
