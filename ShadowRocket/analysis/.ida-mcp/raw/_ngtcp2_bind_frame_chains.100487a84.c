// _ngtcp2_bind_frame_chains @ 0x100487a84
__int64 __fastcall ngtcp2_bind_frame_chains(__int64 a1, __int64 a2, __int64 a3)
{
  _QWORD *v5; // x8
  _QWORD *v6; // x0

  if ( *(_QWORD *)(a2 + 8) )
    sub_10052A6C0();
  v5 = *(_QWORD **)(a1 + 8);
  if ( v5 )
    goto LABEL_5;
  v6 = (_QWORD *)ngtcp2_mem_calloc(a3, 1, 16);
  if ( v6 )
  {
    *(_QWORD *)(a1 + 8) = v6;
    ++*v6;
    v5 = *(_QWORD **)(a1 + 8);
LABEL_5:
    *(_QWORD *)(a2 + 8) = v5;
    ++*v5;
    return 0;
  }
  return 4294966795LL;
}
