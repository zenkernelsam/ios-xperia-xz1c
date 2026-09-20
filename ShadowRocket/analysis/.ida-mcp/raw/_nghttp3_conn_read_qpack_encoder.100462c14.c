// _nghttp3_conn_read_qpack_encoder @ 0x100462c14
__int64 __fastcall nghttp3_conn_read_qpack_encoder(__int64 a1, __int64 a2, __int64 a3, __int64 a4)
{
  __int64 encoder; // x19
  __int64 v7; // x22
  unsigned __int64 ricnt2; // x23
  __int64 v9; // x27
  __int64 v10; // x24
  char *v11; // x25
  __int64 v12; // x4
  int v13; // w5
  __int64 v14; // x0
  int v15; // w2
  unsigned int (__fastcall *v16)(__int64, _QWORD, __int64, _QWORD, _QWORD); // x8
  __int64 v18; // [xsp+8h] [xbp-58h] BYREF

  encoder = nghttp3_qpack_decoder_read_encoder(a1 + 344);
  if ( (encoder & 0x8000000000000000LL) == 0 )
  {
    while ( 2 )
    {
      if ( !(unsigned int)nghttp3_pq_empty(a1 + 1688) )
      {
        v7 = nghttp3_pq_top(a1 + 1688);
        ricnt2 = nghttp3_qpack_stream_context_get_ricnt2(v7 + 208);
        if ( ricnt2 <= nghttp3_qpack_decoder_get_icnt(a1 + 344) )
        {
          nghttp3_conn_qpack_blocked_streams_pop(a1);
          *(_QWORD *)v7 = -1;
          *(_WORD *)(v7 + 584) &= ~0x10u;
          if ( !(unsigned int)nghttp3_client_stream_bidi(*(_QWORD *)(v7 - 24)) )
            sub_100526160();
          do
          {
            v9 = *(_QWORD *)(v7 + 200);
            if ( !v9 )
              break;
            v10 = nghttp3_ringbuf_get(v7 + 160, 0);
            v11 = *(char **)(v10 + 16);
            v12 = nghttp3_buf_len(v10);
            if ( v9 == 1 )
              v13 = (*(unsigned __int16 *)(v7 + 584) >> 5) & 1;
            else
              v13 = 0;
            v14 = nghttp3_conn_read_bidi(a1, &v18, v7 - 56, v11, v12, v13, a4);
            v15 = v14;
            if ( v14 < 0 )
              goto LABEL_17;
            *(_QWORD *)(v10 + 16) += v18;
            if ( v14 )
            {
              v16 = *(unsigned int (__fastcall **)(__int64, _QWORD, __int64, _QWORD, _QWORD))(a1 + 152);
              if ( v16 )
              {
                if ( v16(a1, *(_QWORD *)(v7 - 24), v14, *(_QWORD *)(a1 + 2096), *(_QWORD *)(v7 + 400)) )
                  return -902;
              }
            }
            if ( !nghttp3_buf_len(v10) )
            {
              nghttp3_buf_free(v10, *(_QWORD *)(v7 - 56));
              nghttp3_ringbuf_pop_front(v7 + 160);
            }
          }
          while ( (*(_WORD *)(v7 + 584) & 0x10) == 0 );
          v15 = 0;
LABEL_17:
          if ( !v15 )
            continue;
          return v15;
        }
      }
      break;
    }
  }
  return encoder;
}
