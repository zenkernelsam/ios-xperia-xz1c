// _ngtcp2_transport_params_default_versioned @ 0x1004986bc
__int64 __fastcall ngtcp2_transport_params_default_versioned(__int64 result, __int64 a2)
{
  __int64 v2; // x0
  __int64 v3; // x1
  __int64 v4; // x2
  __int64 v5; // x3

  if ( (_DWORD)result == 1 )
  {
    *(_QWORD *)(a2 + 336) = 0;
    *(_OWORD *)(a2 + 304) = 0u;
    *(_OWORD *)(a2 + 320) = 0u;
    *(_OWORD *)(a2 + 272) = 0u;
    *(_OWORD *)(a2 + 288) = 0u;
    *(_OWORD *)(a2 + 240) = 0u;
    *(_OWORD *)(a2 + 256) = 0u;
    *(_OWORD *)(a2 + 208) = 0u;
    *(_OWORD *)(a2 + 224) = 0u;
    *(_OWORD *)(a2 + 176) = 0u;
    *(_OWORD *)(a2 + 192) = 0u;
    *(_OWORD *)(a2 + 144) = 0u;
    *(_OWORD *)(a2 + 160) = 0u;
    *(_OWORD *)(a2 + 112) = 0u;
    *(_OWORD *)(a2 + 128) = 0u;
    *(_OWORD *)(a2 + 80) = 0u;
    *(_OWORD *)(a2 + 96) = 0u;
    *(_OWORD *)(a2 + 48) = 0u;
    *(_OWORD *)(a2 + 64) = 0u;
    *(_OWORD *)(a2 + 16) = 0u;
    *(_OWORD *)(a2 + 32) = 0u;
    *(_OWORD *)a2 = 0u;
    *(_OWORD *)(a2 + 248) = xmmword_10066FD50;
    *(_QWORD *)(a2 + 264) = 3;
    *(_QWORD *)(a2 + 272) = 25000000;
  }
  else
  {
    v2 = ngtcp2_unreachable_fail("ngtcp2_transport_params.c", 45, "ngtcp2_transport_params_default_versioned");
    return ngtcp2_transport_params_encode_versioned(v2, v3, v4, v5);
  }
  return result;
}
