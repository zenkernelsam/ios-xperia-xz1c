// _ngtcp2_scid_init @ 0x100472888
__n128 __fastcall ngtcp2_scid_init(__int64 a1, __int64 a2, __int64 a3)
{
  __n128 result; // q0
  __int128 v4; // [xsp+10h] [xbp-20h]

  result = *(__n128 *)a3;
  v4 = *(_OWORD *)(a3 + 16);
  *(_QWORD *)a1 = -1;
  *(_QWORD *)(a1 + 8) = a2;
  *(__n128 *)(a1 + 16) = result;
  *(_OWORD *)(a1 + 32) = v4;
  *(_QWORD *)(a1 + 48) = -1;
  *(_BYTE *)(a1 + 56) = 0;
  return result;
}
