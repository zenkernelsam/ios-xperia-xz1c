// _nghttp2_bufs_free @ 0x1004532f4
_QWORD **__fastcall nghttp2_bufs_free(_QWORD **result)
{
  _QWORD *v1; // x19
  _QWORD *v2; // x20
  __int64 v3; // x21
  _QWORD *v4; // x22

  if ( result )
  {
    v1 = result;
    v2 = *result;
    if ( *result )
    {
      do
      {
        v3 = v1[2];
        v4 = (_QWORD *)*v2;
        nghttp2_mem_free(v3, v2[1]);
        v2[1] = 0;
        result = (_QWORD **)nghttp2_mem_free(v3, v2);
        v2 = v4;
      }
      while ( v4 );
    }
    *v1 = 0;
  }
  return result;
}
