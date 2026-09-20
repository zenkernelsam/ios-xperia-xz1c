// _ngtcp2_rtb_entry_objalloc_del @ 0x100494908
_QWORD *__fastcall ngtcp2_rtb_entry_objalloc_del(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  ngtcp2_frame_chain_list_objalloc_del(*(_QWORD **)(a1 + 24), a3, a4);
  *(_QWORD *)(a1 + 24) = 0;
  return ngtcp2_opl_push((_QWORD *)(a2 + 56), (_QWORD *)a1);
}
