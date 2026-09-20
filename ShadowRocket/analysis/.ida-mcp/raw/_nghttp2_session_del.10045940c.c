// _nghttp2_session_del @ 0x10045940c size=0xe0
__int64 __fastcall nghttp2_session_del(__int64 result)
{
  __int64 v1; // x19
  _QWORD *v2; // x20
  _QWORD *v3; // x21
  __int64 i; // x20

  if ( result )
  {
    v1 = result;
    v2 = *(_QWORD **)(result + 2424);
    if ( v2 )
    {
      do
      {
        v3 = (_QWORD *)*v2;
        nghttp2_mem_free(v1 + 2376, v2[1]);
        nghttp2_mem_free(v1 + 2376, v2);
        v2 = v3;
      }
      while ( v3 );
    }
    for ( i = 128; i != 448; i += 40 )
      nghttp2_pq_free(v1 + i);
    nghttp2_map_each(v1, sub_100459528, v1);
    nghttp2_map_free(v1);
    sub_10045959C(v1 + 56, v1 + 2376);
    sub_10045959C(v1 + 80, v1 + 2376);
    sub_10045959C(v1 + 104, v1 + 2376);
    sub_1004595EC(v1 + 448, v1 + 2376);
    sub_100459630(v1);
    nghttp2_hd_deflate_free(v1 + 792);
    nghttp2_hd_inflate_free(v1 + 1904);
    nghttp2_bufs_free(v1 + 456);
    return nghttp2_mem_free(v1 + 2376, v1);
  }
  return result;
}