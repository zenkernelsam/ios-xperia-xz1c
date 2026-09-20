// _ngtcp2_frame_chain_new_token_objalloc_new @ 0x100487914
__int64 __fastcall ngtcp2_frame_chain_new_token_objalloc_new(
        __int64 *a1,
        const void *a2,
        size_t a3,
        _QWORD *a4,
        __int64 a5)
{
  __int64 v8; // x0
  __int64 v9; // x0
  __int64 v10; // x22
  void *v11; // x21

  if ( a3 < 0x41 )
  {
    v9 = ngtcp2_objalloc_frame_chain_get(a4);
    *a1 = v9;
    if ( v9 )
    {
      *(_QWORD *)v9 = 0;
      *(_QWORD *)(v9 + 8) = 0;
      *(_DWORD *)(v9 + 16) = 0;
      goto LABEL_6;
    }
  }
  else
  {
    v8 = ngtcp2_mem_malloc(a5, a3 + 104);
    *a1 = v8;
    if ( v8 )
    {
      *(_QWORD *)v8 = 0;
      *(_QWORD *)(v8 + 8) = 0;
      *(_DWORD *)(v8 + 16) = 1;
LABEL_6:
      v10 = *a1;
      *(_QWORD *)(*a1 + 24) = 7;
      v11 = (void *)(*a1 + 104);
      memcpy(v11, a2, a3);
      *(_QWORD *)(v10 + 32) = v11;
      *(_QWORD *)(v10 + 40) = a3;
      return 0;
    }
  }
  return 4294966795LL;
}
