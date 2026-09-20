// _nghttp3_stream_new @ 0x10046c828
__int64 __fastcall nghttp3_stream_new(_QWORD *a1, __int64 a2, _QWORD *a3, __int64 a4, __int64 a5, __int64 a6)
{
  _QWORD *v12; // x0
  _QWORD *v13; // x22
  _QWORD *v14; // x24

  v12 = nghttp3_objalloc_stream_get(a5);
  if ( !v12 )
    return 4294966395LL;
  v13 = v12;
  *v12 = a6;
  v12[1] = a4;
  v12[2] = a5;
  *(_OWORD *)(v12 + 5) = 0u;
  *(_OWORD *)(v12 + 3) = 0u;
  v14 = v12 + 3;
  v12[7] = -1;
  bzero(v12 + 8, 0x220u);
  *((_OWORD *)v13 + 38) = xmmword_100612730;
  v13[78] = 3;
  *((_DWORD *)v13 + 158) = -1;
  *(_QWORD *)((char *)v13 + 636) = 0;
  *((_DWORD *)v13 + 161) = 0;
  nghttp3_tnode_init(v14, a2);
  nghttp3_ringbuf_init(v13 + 9, 0, 32, a6);
  nghttp3_ringbuf_init(v13 + 15, 0, 32, a6);
  nghttp3_ringbuf_init(v13 + 21, 0, 40, a6);
  nghttp3_ringbuf_init(v13 + 27, 0, 32, a6);
  nghttp3_qpack_stream_context_init((__int64)(v13 + 33), a2, a6);
  if ( a3 )
    v13[8] = *a3;
  *a1 = v13;
  return 0;
}
