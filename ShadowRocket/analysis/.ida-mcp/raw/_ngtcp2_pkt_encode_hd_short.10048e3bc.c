// _ngtcp2_pkt_encode_hd_short @ 0x10048e3bc
__int64 __fastcall ngtcp2_pkt_encode_hd_short(_BYTE *a1, unsigned __int64 a2, __int64 *a3)
{
  __int64 v3; // x8
  unsigned __int64 v4; // x19
  char v7; // w8
  char v8; // w9
  _BYTE *v9; // x0
  __int64 v10; // x2

  v3 = a3[11];
  v4 = *a3 + v3 + 1;
  if ( v4 > a2 )
    return -202;
  v7 = v3 - 1;
  *a1 = v7;
  v8 = *((_BYTE *)a3 + 109);
  if ( (v8 & 2) == 0 )
  {
    v7 |= 0x40u;
    *a1 = v7;
    v8 = *((_BYTE *)a3 + 109);
  }
  if ( (v8 & 4) != 0 )
    *a1 = v7 | 4;
  v9 = a1 + 1;
  v10 = *a3;
  if ( *a3 )
    v9 = (_BYTE *)ngtcp2_cpymem(v9, a3 + 1, v10);
  if ( ngtcp2_put_pkt_num(v9, a3[8], a3[11]) - (_QWORD)a1 != v4 )
    sub_10052AC38();
  return v4;
}
