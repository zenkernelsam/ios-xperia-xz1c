// _ngtcp2_dcid_copy @ 0x10047297c
__n128 __fastcall ngtcp2_dcid_copy(__int64 a1, __int64 a2)
{
  char v4; // w9
  __int128 v5; // q0
  char v6; // w8
  __n128 result; // q0

  v4 = *(_BYTE *)(a2 + 176);
  *(_QWORD *)a1 = *(_QWORD *)a2;
  v5 = *(_OWORD *)(a2 + 8);
  *(_OWORD *)(a1 + 24) = *(_OWORD *)(a2 + 24);
  *(_OWORD *)(a1 + 8) = v5;
  if ( (v4 & 2) != 0 )
  {
    *(_OWORD *)(a1 + 177) = *(_OWORD *)(a2 + 177);
    v6 = 2;
  }
  else
  {
    v6 = 0;
  }
  *(_BYTE *)(a1 + 176) = v6;
  ngtcp2_path_storage_zero(a1 + 40);
  *(_QWORD *)(a1 + 136) = -1;
  *(_QWORD *)(a1 + 144) = -1;
  *(_QWORD *)(a1 + 152) = 0;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 168) = 1200;
  ngtcp2_path_copy(a1 + 40);
  *(_OWORD *)(a1 + 136) = *(_OWORD *)(a2 + 136);
  *(_BYTE *)(a1 + 176) = *(_BYTE *)(a2 + 176);
  result = *(__n128 *)(a2 + 152);
  *(__n128 *)(a1 + 152) = result;
  *(_QWORD *)(a1 + 168) = *(_QWORD *)(a2 + 168);
  return result;
}
