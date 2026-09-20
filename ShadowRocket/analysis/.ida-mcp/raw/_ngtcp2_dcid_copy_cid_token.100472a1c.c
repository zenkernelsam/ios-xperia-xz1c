// _ngtcp2_dcid_copy_cid_token @ 0x100472a1c
__n128 __fastcall ngtcp2_dcid_copy_cid_token(__int64 a1, __int64 a2)
{
  __n128 result; // q0
  char v3; // w8

  *(_QWORD *)a1 = *(_QWORD *)a2;
  result = *(__n128 *)(a2 + 8);
  *(_OWORD *)(a1 + 24) = *(_OWORD *)(a2 + 24);
  *(__n128 *)(a1 + 8) = result;
  v3 = *(_BYTE *)(a1 + 176);
  if ( (*(_BYTE *)(a2 + 176) & 2) != 0 )
  {
    *(_BYTE *)(a1 + 176) = v3 | 2;
    result = *(__n128 *)(a2 + 177);
    *(__n128 *)(a1 + 177) = result;
  }
  else if ( (*(_BYTE *)(a1 + 176) & 2) != 0 )
  {
    *(_BYTE *)(a1 + 176) = v3 & 0xFD;
  }
  return result;
}
