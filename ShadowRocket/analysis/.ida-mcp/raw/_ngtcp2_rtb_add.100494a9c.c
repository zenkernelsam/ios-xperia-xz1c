// _ngtcp2_rtb_add @ 0x100494a9c
__int64 __fastcall ngtcp2_rtb_add(__int64 a1, __int64 a2, __int64 a3)
{
  __int64 v6; // x20
  __int16 v7; // w8

  v6 = ngtcp2_ksl_insert(a1 + 16, 0, (const void *)(a2 + 8), a2);
  if ( (_DWORD)v6 )
    return v6;
  if ( *(_QWORD *)(a1 + 224) > *(_QWORD *)(a2 + 8) )
    sub_10052B7F0();
  *(_QWORD *)(a3 + 136) += *(_QWORD *)(a2 + 48);
  *(_QWORD *)(a1 + 232) += *(_QWORD *)(a2 + 48);
  ngtcp2_rst_on_pkt_sent(*(_QWORD **)(a1 + 144), a2, a3);
  ngtcp2_rst_update_app_limited();
  v7 = *(_WORD *)(a2 + 112);
  if ( (v7 & 4) == 0 )
  {
    if ( (v7 & 2) == 0 )
      goto LABEL_5;
LABEL_9:
    ++*(_QWORD *)(a1 + 200);
    if ( (*(_WORD *)(a2 + 112) & 0x100) == 0 )
      return v6;
    goto LABEL_6;
  }
  ++*(_QWORD *)(a1 + 192);
  v7 = *(_WORD *)(a2 + 112);
  if ( (v7 & 2) != 0 )
    goto LABEL_9;
LABEL_5:
  if ( (v7 & 0x100) != 0 )
LABEL_6:
    ++*(_QWORD *)(a1 + 208);
  return v6;
}
