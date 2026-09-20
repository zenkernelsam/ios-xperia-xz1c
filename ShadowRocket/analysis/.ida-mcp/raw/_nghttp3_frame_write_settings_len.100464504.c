// _nghttp3_frame_write_settings_len @ 0x100464504
unsigned __int64 __fastcall nghttp3_frame_write_settings_len(unsigned __int64 *a1, __int64 a2)
{
  __int64 v4; // x23
  unsigned __int64 v5; // x24
  unsigned __int64 v6; // x19
  __int64 v7; // x22
  __int64 v8; // x1
  __int64 v9; // x20
  __int64 v10; // x1

  if ( *(_QWORD *)(a2 + 8) )
  {
    v4 = 0;
    v5 = 0;
    v6 = 0;
    do
    {
      v7 = nghttp3_put_uvarintlen(*(_QWORD *)(*(_QWORD *)(a2 + 16) + v4), a2);
      v6 += v7 + nghttp3_put_uvarintlen(*(_QWORD *)(*(_QWORD *)(a2 + 16) + v4 + 8), v8);
      ++v5;
      v4 += 16;
    }
    while ( v5 < *(_QWORD *)(a2 + 8) );
  }
  else
  {
    v6 = 0;
  }
  *a1 = v6;
  v9 = nghttp3_put_uvarintlen(4u, a2);
  return v9 + v6 + nghttp3_put_uvarintlen(v6, v10);
}
