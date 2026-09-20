// _tcp_seg_free @ 0x100443a04
__int64 __fastcall tcp_seg_free(__int64 result)
{
  _QWORD *v1; // x19
  __int64 v2; // x0

  if ( result )
  {
    v1 = (_QWORD *)result;
    v2 = *(_QWORD *)(result + 8);
    if ( v2 )
      pbuf_free(v2);
    return memp_free(2, v1);
  }
  return result;
}
