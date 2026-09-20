// _ngtcp2_pkt_decode_hd_short @ 0x10048e160
__int64 __fastcall ngtcp2_pkt_decode_hd_short(
        __int64 a1,
        unsigned __int8 *a2,
        unsigned __int64 a3,
        unsigned __int64 a4)
{
  unsigned __int64 v5; // x19
  char v7; // w22

  if ( a4 >= 0x15 )
    sub_10052ABE8();
  v5 = a4 + 1;
  if ( a4 + 1 > a3 || (char)*a2 < 0 )
    return -201;
  v7 = 2 * (*a2 < 0x40u);
  *(_BYTE *)(a1 + 108) = 64;
  ngtcp2_cid_init((unsigned __int64 *)a1, (__int64)(a2 + 1), a4);
  ngtcp2_cid_zero((_OWORD *)(a1 + 32));
  *(_BYTE *)(a1 + 109) = v7;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_OWORD *)(a1 + 80) = 0u;
  *(_OWORD *)(a1 + 92) = 0u;
  if ( a4 + 1 != v5 )
    sub_10052ABC0();
  return v5;
}
