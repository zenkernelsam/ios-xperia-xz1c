// _ngtcp2_frame_chain_objalloc_new @ 0x100487854
__int64 __fastcall ngtcp2_frame_chain_objalloc_new(__int64 *a1, _QWORD *a2)
{
  __int64 v3; // x0
  __int64 v4; // x8

  v3 = ngtcp2_objalloc_frame_chain_get(a2);
  *a1 = v3;
  if ( !v3 )
    return 4294966795LL;
  v4 = v3;
  *(_QWORD *)v4 = 0;
  *(_QWORD *)(v4 + 8) = 0;
  *(_DWORD *)(v4 + 16) = 0;
  return 0;
}
