// _nghttp3_qpack_encoder_process_dtable_update @ 0x100467518
__int64 __fastcall nghttp3_qpack_encoder_process_dtable_update(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  unsigned __int64 v5; // x2

  nghttp3_qpack_encoder_shrink_dtable(a1);
  if ( *(_QWORD *)(a1 + 80) < *(_QWORD *)(a1 + 56) || (*(_BYTE *)(a1 + 1028) & 1) == 0 )
    return 0;
  v5 = *(_QWORD *)(a1 + 1008);
  if ( *(_QWORD *)(a1 + 1000) < v5 )
  {
    result = sub_100467E14(a2, 32, *(_QWORD *)(a1 + 1000), 5, *(_QWORD *)(a1 + 48));
    if ( (_DWORD)result )
      return result;
    v5 = *(_QWORD *)(a1 + 1008);
  }
  result = sub_100467E14(a2, 32, v5, 5, *(_QWORD *)(a1 + 48));
  if ( !(_DWORD)result )
  {
    *(_BYTE *)(a1 + 1028) &= ~1u;
    *(_QWORD *)(a1 + 1000) = -1;
    *(_QWORD *)(a1 + 80) = *(_QWORD *)(a1 + 1008);
  }
  return result;
}
