// _ngtcp2_rtb_entry_objalloc_new @ 0x100494874
__int64 __fastcall ngtcp2_rtb_entry_objalloc_new(
        _QWORD *a1,
        __int64 a2,
        __int64 a3,
        __int64 a4,
        __int64 a5,
        __int16 a6,
        __int64 a7)
{
  _QWORD *v13; // x0
  _QWORD *v14; // x8
  __int64 v16; // x9
  __int16 v17; // w10

  v13 = ngtcp2_objalloc_rtb_entry_get(a7);
  *a1 = v13;
  if ( !v13 )
    return 4294966795LL;
  v14 = v13;
  v16 = *(_QWORD *)(a2 + 64);
  v17 = *(_WORD *)(a2 + 108);
  *v14 = 0;
  v14[1] = v16;
  *((_WORD *)v14 + 8) = v17;
  v14[3] = a3;
  v14[4] = a4;
  v14[5] = -1;
  v14[6] = a5;
  *(_OWORD *)(v14 + 7) = 0u;
  *(_OWORD *)(v14 + 9) = 0u;
  *(_OWORD *)(v14 + 11) = 0u;
  v14[13] = 0;
  *((_WORD *)v14 + 56) = a6;
  return 0;
}
