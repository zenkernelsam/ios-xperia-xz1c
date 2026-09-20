// _ngtcp2_rst_on_pkt_sent @ 0x1004946e0
_QWORD *__fastcall ngtcp2_rst_on_pkt_sent(_QWORD *result, __int64 a2, __int64 a3)
{
  __int64 v3; // x8
  __int64 v4; // x8

  if ( *(_QWORD *)(a3 + 136) == *(_QWORD *)(a2 + 48) )
  {
    v3 = *(_QWORD *)(a2 + 32);
    result[11] = v3;
    result[12] = v3;
  }
  else
  {
    v3 = result[12];
  }
  *(_QWORD *)(a2 + 72) = v3;
  *(_QWORD *)(a2 + 64) = result[11];
  *(_QWORD *)(a2 + 56) = result[10];
  *(_DWORD *)(a2 + 104) = result[13] != 0;
  *(_QWORD *)(a2 + 80) = *(_QWORD *)(a3 + 136);
  *(_QWORD *)(a2 + 88) = result[14];
  v4 = result[15] + 1LL;
  result[15] = v4;
  *(_QWORD *)(a2 + 96) = v4;
  return result;
}
