// _VLESS_STREAM_is_direct_write @ 0x1004ce248
__int64 __fastcall VLESS_STREAM_is_direct_write(__int64 a1)
{
  int v2; // w8
  __int64 v3; // x9
  __int64 result; // x0

  if ( !a1 )
    return 1;
  v2 = *(_DWORD *)(a1 + 40);
  v3 = *(_QWORD *)(a1 + 200);
  if ( (v2 & 0x40) != 0 )
  {
    if ( !v3 )
      goto LABEL_12;
    return 0;
  }
  if ( v3 )
    return 0;
  if ( (v2 & 8) != 0 )
  {
LABEL_8:
    *(_DWORD *)(a1 + 40) = v2 | 0x40;
LABEL_12:
    sub_1004CE2CC(a1);
    sub_1004CCFA4(a1);
    sub_1004CD064(a1);
    return 1;
  }
  result = *(_QWORD *)a1;
  if ( *(_QWORD *)a1 )
  {
    result = VLESS_VISION_is_direct_write();
    if ( (_DWORD)result )
    {
      v2 = *(_DWORD *)(a1 + 40);
      goto LABEL_8;
    }
  }
  return result;
}
