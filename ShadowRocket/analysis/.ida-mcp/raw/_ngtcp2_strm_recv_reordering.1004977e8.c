// _ngtcp2_strm_recv_reordering @ 0x1004977e8
__int64 __fastcall ngtcp2_strm_recv_reordering(__int64 a1, __int64 a2, __int64 a3, unsigned __int64 a4)
{
  __int64 v8; // x23
  __int64 v9; // x20
  __int64 v10; // x0
  int v11; // w0
  int v12; // w24
  unsigned __int64 v14; // x1

  v8 = *(_QWORD *)(a1 + 112);
  if ( !v8 )
  {
    v10 = ngtcp2_mem_malloc(*(_QWORD *)(a1 + 168), 280);
    if ( !v10 )
      return -501;
    v8 = v10;
    v11 = ngtcp2_rob_init(v10, 0x2000, *(_QWORD *)(a1 + 168));
    if ( v11 )
    {
      v12 = v11;
      ngtcp2_mem_free(*(_QWORD *)(a1 + 168), v8);
      return v12;
    }
    *(_QWORD *)(a1 + 112) = v8;
    v14 = *(_QWORD *)(a1 + 120);
    if ( v14 )
    {
      ngtcp2_rob_remove_prefix(v8, v14);
      v8 = *(_QWORD *)(a1 + 112);
    }
    if ( (*(_BYTE *)(a1 + 201) & 0x20) != 0 )
    {
      ngtcp2_rob_discard_data(v8);
      v8 = *(_QWORD *)(a1 + 112);
    }
  }
  v9 = ngtcp2_rob_push(v8, a4, a2, a3);
  if ( (v9 & 0x8000000000000000LL) == 0 && (unsigned __int64)ngtcp2_ksl_len(*(_QWORD *)(a1 + 112)) >= 0xFA0 )
    return -228;
  return v9;
}
