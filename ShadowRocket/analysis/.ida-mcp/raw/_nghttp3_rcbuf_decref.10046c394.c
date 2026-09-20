// _nghttp3_rcbuf_decref @ 0x10046c394
__int64 __fastcall nghttp3_rcbuf_decref(__int64 result)
{
  int v1; // w8
  int v2; // w8

  if ( result )
  {
    v1 = *(_DWORD *)(result + 24);
    if ( v1 != -1 )
    {
      if ( v1 <= 0 )
        sub_1005271F0(result, result);
      v2 = v1 - 1;
      *(_DWORD *)(result + 24) = v2;
      if ( !v2 )
        return nghttp3_mem_free(*(_QWORD *)result, result);
    }
  }
  return result;
}
