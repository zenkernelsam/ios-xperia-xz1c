// _ngtcp2_pkt_hd_init @ 0x10048de28
void __fastcall ngtcp2_pkt_hd_init(
        __int64 a1,
        char a2,
        char a3,
        _OWORD *a4,
        _OWORD *a5,
        __int64 a6,
        __int64 a7,
        int a8)
{
  __int128 v13; // q1
  __int128 v14; // q1

  *(_BYTE *)(a1 + 109) = a2;
  *(_BYTE *)(a1 + 108) = a3;
  if ( !a4 )
  {
    ngtcp2_cid_zero((_OWORD *)a1);
    if ( a5 )
      goto LABEL_3;
LABEL_5:
    ngtcp2_cid_zero((_OWORD *)(a1 + 32));
    goto LABEL_6;
  }
  v13 = a4[1];
  *(_OWORD *)a1 = *a4;
  *(_OWORD *)(a1 + 16) = v13;
  if ( !a5 )
    goto LABEL_5;
LABEL_3:
  v14 = a5[1];
  *(_OWORD *)(a1 + 32) = *a5;
  *(_OWORD *)(a1 + 48) = v14;
LABEL_6:
  *(_QWORD *)(a1 + 64) = a6;
  *(_QWORD *)(a1 + 72) = 0;
  *(_QWORD *)(a1 + 80) = 0;
  *(_QWORD *)(a1 + 88) = a7;
  *(_DWORD *)(a1 + 104) = a8;
  *(_QWORD *)(a1 + 96) = 0;
}
