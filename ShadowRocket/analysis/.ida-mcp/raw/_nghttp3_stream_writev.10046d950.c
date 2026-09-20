// _nghttp3_stream_writev @ 0x10046d950
__int64 __fastcall nghttp3_stream_writev(__int64 a1, int *a2, char *a3, __int64 a4)
{
  unsigned __int64 v7; // x25
  unsigned __int64 v8; // x22
  char *v9; // x26
  char *v10; // x24
  __int64 v11; // x23
  __int64 v12; // x0
  bool v13; // zf
  int v14; // w8

  if ( !a4 )
    sub_100527588();
  v7 = *(_QWORD *)(a1 + 208);
  v8 = *(_QWORD *)(a1 + 472);
  if ( v8 >= v7 )
  {
    v10 = a3;
  }
  else
  {
    v9 = &a3[16 * a4];
    v10 = a3;
    do
    {
      v11 = nghttp3_ringbuf_get((_QWORD *)(a1 + 168), v8);
      v12 = nghttp3_buf_len(v11);
      if ( v12 )
      {
        *(_QWORD *)v10 = *(_QWORD *)(v11 + 16);
        *((_QWORD *)v10 + 1) = v12;
        v10 += 16;
      }
      ++v8;
    }
    while ( v8 < v7 && v10 != v9 );
  }
  if ( *(_QWORD *)(a1 + 112) )
    v13 = 0;
  else
    v13 = v8 == v7;
  if ( v13 )
    v14 = (*(unsigned __int16 *)(a1 + 640) >> 3) & 1;
  else
    v14 = 0;
  *a2 = v14;
  return (v10 - a3) >> 4;
}
