// _ngtcp2_frame_chain_stream_datacnt_objalloc_new @ 0x100487898
__int64 __fastcall ngtcp2_frame_chain_stream_datacnt_objalloc_new(
        __int64 a1,
        unsigned __int64 a2,
        _QWORD *a3,
        __int64 a4)
{
  __int64 v5; // x0
  __int64 v6; // x0

  if ( a2 < 5 )
  {
    v6 = ngtcp2_objalloc_frame_chain_get(a3);
    *(_QWORD *)a1 = v6;
    if ( v6 )
    {
      *(_QWORD *)v6 = 0;
      *(_QWORD *)(v6 + 8) = 0;
      *(_DWORD *)(v6 + 16) = 0;
      goto LABEL_6;
    }
  }
  else
  {
    v5 = ngtcp2_mem_malloc(a4, 16 * a2 + 104);
    *(_QWORD *)a1 = v5;
    if ( v5 )
    {
      *(_QWORD *)v5 = 0;
      *(_QWORD *)(v5 + 8) = 0;
      *(_DWORD *)(v5 + 16) = 1;
LABEL_6:
      *(_QWORD *)(*(_QWORD *)a1 + 64LL) = *(_QWORD *)a1 + 104LL;
      return 0;
    }
  }
  return 4294966795LL;
}
