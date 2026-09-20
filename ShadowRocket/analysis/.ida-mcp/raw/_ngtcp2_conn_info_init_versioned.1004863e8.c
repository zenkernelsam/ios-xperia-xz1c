// _ngtcp2_conn_info_init_versioned @ 0x1004863e8
__n128 __fastcall ngtcp2_conn_info_init_versioned(int a1, __int64 a2, __int64 a3)
{
  __n128 result; // q0

  *(_OWORD *)a2 = *(_OWORD *)a3;
  *(_OWORD *)(a2 + 16) = *(_OWORD *)(a3 + 16);
  result = *(__n128 *)(a3 + 112);
  *(__n128 *)(a2 + 32) = result;
  *(_QWORD *)(a2 + 48) = *(_QWORD *)(a3 + 136);
  if ( a1 == 2 )
  {
    *(_OWORD *)(a2 + 56) = *(_OWORD *)(a3 + 176);
    *(_OWORD *)(a2 + 72) = *(_OWORD *)(a3 + 192);
    *(_OWORD *)(a2 + 88) = *(_OWORD *)(a3 + 208);
    result = *(__n128 *)(a3 + 224);
    *(__n128 *)(a2 + 104) = result;
  }
  return result;
}
