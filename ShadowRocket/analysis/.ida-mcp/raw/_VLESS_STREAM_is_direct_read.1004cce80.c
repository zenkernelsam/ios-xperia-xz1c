// _VLESS_STREAM_is_direct_read @ 0x1004cce80
__int64 __fastcall VLESS_STREAM_is_direct_read(__int64 a1)
{
  __int64 v2; // x8
  __int64 result; // x0

  if ( !a1 )
    return 1;
  v2 = *(_QWORD *)(a1 + 168);
  if ( (*(_BYTE *)(a1 + 40) & 0x20) != 0 )
  {
    if ( !v2 && !*(_QWORD *)(a1 + 120) && !*(_QWORD *)(a1 + 88) )
      goto LABEL_14;
    return 0;
  }
  if ( v2 || *(_QWORD *)(a1 + 120) || *(_QWORD *)(a1 + 88) )
    return 0;
  result = sub_1004CD0DC(a1);
  if ( (_DWORD)result )
  {
    *(_DWORD *)(a1 + 40) |= 0x20u;
LABEL_14:
    sub_1004CCF1C(a1);
    sub_1004CCFA4(a1);
    sub_1004CD064(a1);
    return 1;
  }
  return result;
}
