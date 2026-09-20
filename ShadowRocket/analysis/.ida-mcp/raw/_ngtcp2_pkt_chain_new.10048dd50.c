// _ngtcp2_pkt_chain_new @ 0x10048dd50
__int64 __fastcall ngtcp2_pkt_chain_new(
        __int64 *a1,
        __int64 a2,
        _QWORD *a3,
        const void *a4,
        size_t a5,
        __int64 a6,
        __int64 a7,
        __int64 a8)
{
  __int64 v15; // x0
  __int64 v16; // x8

  v15 = ngtcp2_mem_malloc(a8, a5 + 144);
  *a1 = v15;
  if ( !v15 )
    return 4294966795LL;
  ngtcp2_path_storage_init2(v15, a2);
  *(_QWORD *)(*a1 + 96) = *a3;
  *(_QWORD *)(*a1 + 104) = 0;
  *(_QWORD *)(*a1 + 112) = *a1 + 144;
  v16 = *a1;
  *(_QWORD *)(v16 + 120) = a5;
  *(_QWORD *)(v16 + 128) = a6;
  *(_QWORD *)(v16 + 136) = a7;
  memcpy(*(void **)(v16 + 112), a4, a5);
  return 0;
}
