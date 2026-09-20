// _ngtcp2_frame_chain_objalloc_del @ 0x1004879b8
__int64 __fastcall ngtcp2_frame_chain_objalloc_del(__int64 result, __int64 a2, __int64 a3)
{
  __int64 v5; // x19
  _QWORD *v6; // x1

  if ( result )
  {
    v5 = result;
    v6 = *(_QWORD **)(result + 8);
    if ( v6 )
    {
      if ( (*v6)-- == 1 )
        ngtcp2_mem_free(a3, v6);
    }
    if ( (*(_BYTE *)(v5 + 16) & 1) != 0 )
      return ngtcp2_mem_free(a3, v5);
    else
      return ngtcp2_opl_push(a2 + 56, v5);
  }
  return result;
}
