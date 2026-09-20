// _masque_config_init @ 0x1004471dc
double __fastcall masque_config_init(__int64 a1)
{
  double result; // d0

  if ( a1 )
  {
    *(_OWORD *)a1 = 0u;
    *(_OWORD *)(a1 + 16) = 0u;
    *(_OWORD *)(a1 + 112) = 0u;
    *(_OWORD *)(a1 + 128) = 0u;
    *(_OWORD *)(a1 + 32) = 0u;
    *(_OWORD *)(a1 + 48) = 0u;
    *(_DWORD *)a1 = 0;
    *(_WORD *)(a1 + 16) = 443;
    *(_QWORD *)(a1 + 24) = "consumer-masque.cloudflareclient.com";
    *(_QWORD *)(a1 + 32) = "https://cloudflareaccess.com";
    *(_OWORD *)(a1 + 64) = 0u;
    *(_DWORD *)(a1 + 74) = 78644480;
    *(_OWORD *)(a1 + 80) = xmmword_100664A30;
    *(_OWORD *)(a1 + 96) = 0u;
    *(_BYTE *)(a1 + 128) = 1;
    return 0.0;
  }
  return result;
}
