// _nghttp2_rcbuf_decref @ 0x100458d98
__int64 __fastcall nghttp2_rcbuf_decref(__int64 result)
{
  int v1; // w8
  int v2; // w8

  if ( result )
  {
    v1 = *(_DWORD *)(result + 32);
    if ( v1 != -1 )
    {
      if ( v1 <= 0 )
        sub_100525210(result, result);
      v2 = v1 - 1;
      *(_DWORD *)(result + 32) = v2;
      if ( !v2 )
        return nghttp2_mem_free2(*(__int64 (__fastcall **)(__int64, __int64))(result + 8), result, *(_QWORD *)result);
    }
  }
  return result;
}
