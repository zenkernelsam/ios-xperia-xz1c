// _nghttp3_stream_update_ack_offset @ 0x10046dab0
__int64 __fastcall nghttp3_stream_update_ack_offset(__int64 *a1, unsigned __int64 a2)
{
  __int64 v4; // x21
  __int64 v5; // x23
  unsigned __int64 v6; // x9
  unsigned int (__fastcall *v7)(__int64 *, __int64, unsigned __int64, __int64); // x8
  unsigned __int64 v8; // x10
  int v9; // w8
  _QWORD *v10; // x0
  _QWORD **v11; // x22
  __int64 v12; // x9
  __int64 v13; // x8
  __int64 v15; // x0
  __int64 v16; // x1
  __int64 v17; // x2

  if ( !a1[26] )
  {
LABEL_22:
    a1[61] = a2;
    return 0;
  }
  while ( 1 )
  {
    v4 = nghttp3_ringbuf_get(a1 + 21, 0);
    v5 = *(_QWORD *)(v4 + 24) - *(_QWORD *)v4;
    if ( *(_DWORD *)(v4 + 32) == 2 )
    {
      v6 = a1[61];
      if ( v6 < a2 )
      {
        v7 = (unsigned int (__fastcall *)(__int64 *, __int64, unsigned __int64, __int64))a1[8];
        if ( v7 )
        {
          v8 = a1[60] + v5;
          if ( a2 < v8 )
            v8 = a2;
          if ( v7(a1, a1[4], v8 - v6, a1[57]) )
            return 4294966394LL;
        }
      }
    }
    if ( !a1[59] || a1[60] + v5 > a2 )
      goto LABEL_22;
    v9 = *(_DWORD *)(v4 + 32);
    if ( (unsigned int)(v9 - 2) >= 2 )
      break;
LABEL_21:
    nghttp3_ringbuf_pop_front(a1 + 21);
    v12 = a1[59];
    v13 = a1[60] + v5;
    a1[60] = v13;
    a1[61] = v13;
    a1[59] = v12 - 1;
    if ( !a1[26] )
      goto LABEL_22;
  }
  if ( v9 == 1 )
  {
    if ( !a1[20] )
      sub_100527600();
    v10 = (_QWORD *)nghttp3_ringbuf_get(a1 + 15, 0);
    if ( v10[1] != *(_QWORD *)(v4 + 8) )
      sub_1005275D8();
    v11 = (_QWORD **)v10;
    if ( v10[3] == *(_QWORD *)(v4 + 24) )
    {
      if ( nghttp3_buf_cap(v10) == 256 )
        nghttp3_opl_push((_QWORD *)(a1[1] + 56), *v11);
      else
        nghttp3_buf_free((__int64)v11, *a1);
      nghttp3_ringbuf_pop_front(a1 + 15);
    }
    goto LABEL_21;
  }
  if ( !v9 )
  {
    nghttp3_buf_free(v4, *a1);
    goto LABEL_21;
  }
  v15 = nghttp3_unreachable_fail("nghttp3_stream.c", 948, "stream_pop_outq_entry");
  return nghttp3_stream_buffer_data(v15, v16, v17);
}
