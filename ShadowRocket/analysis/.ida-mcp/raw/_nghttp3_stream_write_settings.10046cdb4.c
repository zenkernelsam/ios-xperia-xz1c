// _nghttp3_stream_write_settings @ 0x10046cdb4
__int64 __fastcall nghttp3_stream_write_settings(__int64 a1, __int64 a2)
{
  __int64 *v3; // x8
  __int64 v4; // x11
  __int64 v5; // x12
  __int64 v6; // x10
  __int128 *v7; // x9
  __int64 v8; // x10
  unsigned __int64 v9; // x0
  __int64 result; // x0
  __int64 chunk; // x20
  _BYTE *v12; // x0
  unsigned __int64 v13; // [xsp+8h] [xbp-178h] BYREF
  __int128 v14; // [xsp+10h] [xbp-170h] BYREF
  _QWORD *v15; // [xsp+20h] [xbp-160h]
  __int64 v16; // [xsp+28h] [xbp-158h]
  _BYTE v17[24]; // [xsp+30h] [xbp-150h] BYREF
  _BYTE *v18; // [xsp+48h] [xbp-138h]
  _QWORD v19[6]; // [xsp+58h] [xbp-128h] BYREF
  __int128 v20; // [xsp+88h] [xbp-F8h] BYREF
  __int64 v21; // [xsp+98h] [xbp-E8h] BYREF

  v14 = xmmword_10066F920;
  v15 = v19;
  v16 = 0;
  v3 = *(__int64 **)(a2 + 24);
  v4 = *v3;
  v5 = v3[1];
  v19[0] = 6;
  v19[1] = v4;
  v19[2] = 1;
  v19[3] = v5;
  v6 = v3[3];
  v19[4] = 7;
  v19[5] = v6;
  if ( *((_BYTE *)v3 + 33) )
  {
    v7 = (__int128 *)&v21;
    v20 = xmmword_10066F930;
    *((_QWORD *)&v14 + 1) = 4;
    v8 = 5;
  }
  else
  {
    v7 = &v20;
    v8 = 4;
  }
  if ( *((_BYTE *)v3 + 32) )
  {
    *v7 = xmmword_10066F940;
    *((_QWORD *)&v14 + 1) = v8;
  }
  v9 = nghttp3_frame_write_settings_len(&v13, (__int64)&v14);
  result = nghttp3_stream_ensure_chunk(a1, v9);
  if ( !(_DWORD)result )
  {
    chunk = nghttp3_stream_get_chunk(a1);
    nghttp3_typed_buf_shared_init((__int64)v17, chunk);
    v12 = nghttp3_frame_write_settings(*(_BYTE **)(chunk + 24), (unsigned __int64 *)&v14, v13);
    *(_QWORD *)(chunk + 24) = v12;
    v18 = v12;
    return nghttp3_stream_outq_add(a1, v17);
  }
  return result;
}
