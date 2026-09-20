// _nghttp3_stream_add_outq_offset @ 0x10046da14
unsigned __int64 __fastcall nghttp3_stream_add_outq_offset(unsigned __int64 result, unsigned __int64 a2)
{
  unsigned __int64 v2; // x21
  unsigned __int64 v3; // x19
  unsigned __int64 v4; // x23
  unsigned __int64 v5; // x20
  __int64 v6; // x22
  unsigned __int64 v7; // x8

  v2 = a2;
  v3 = result;
  v4 = *(_QWORD *)(result + 208);
  v5 = *(_QWORD *)(result + 472);
  *(_QWORD *)(result + 464) -= a2;
  if ( v5 >= v4 )
  {
LABEL_5:
    if ( v2 )
      sub_1005275B0();
  }
  else
  {
    while ( 1 )
    {
      v6 = nghttp3_ringbuf_get((_QWORD *)(v3 + 168), v5);
      result = nghttp3_buf_len(v6);
      v7 = v2 - result;
      if ( v2 < result )
        break;
      *(_QWORD *)(v6 + 16) = *(_QWORD *)(v6 + 24);
      ++v5;
      v2 -= result;
      if ( v4 == v5 )
      {
        v5 = v4;
        v2 = v7;
        goto LABEL_5;
      }
    }
    *(_QWORD *)(v6 + 16) += v2;
  }
  *(_QWORD *)(v3 + 472) = v5;
  return result;
}
