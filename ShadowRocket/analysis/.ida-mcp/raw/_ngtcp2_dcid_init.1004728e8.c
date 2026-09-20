// _ngtcp2_dcid_init @ 0x1004728e8
__int64 __fastcall ngtcp2_dcid_init(__int64 a1, __int64 a2, __int128 *a3, _OWORD *a4)
{
  __int128 v5; // q0
  char v6; // w8
  __int64 result; // x0

  *(_QWORD *)a1 = a2;
  v5 = *a3;
  *(_OWORD *)(a1 + 24) = a3[1];
  *(_OWORD *)(a1 + 8) = v5;
  if ( a4 )
  {
    *(_OWORD *)(a1 + 177) = *a4;
    v6 = 2;
  }
  else
  {
    v6 = 0;
  }
  *(_BYTE *)(a1 + 176) = v6;
  result = ngtcp2_path_storage_zero(a1 + 40);
  *(_QWORD *)(a1 + 136) = -1;
  *(_QWORD *)(a1 + 144) = -1;
  *(_QWORD *)(a1 + 152) = 0;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 168) = 1200;
  return result;
}
