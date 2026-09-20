// _nghttp2_frame_pack_settings_payload @ 0x100453d18
__int64 __fastcall nghttp2_frame_pack_settings_payload(__int64 a1, __int64 a2, __int64 a3)
{
  unsigned int *v5; // x21
  __int64 v6; // x22
  unsigned int v7; // t1

  if ( a3 )
  {
    v5 = (unsigned int *)(a2 + 4);
    v6 = a3;
    do
    {
      nghttp2_put_uint16be(a1, *((unsigned __int16 *)v5 - 2));
      v7 = *v5;
      v5 += 2;
      nghttp2_put_uint32be(a1 + 2, v7);
      a1 += 6;
      --v6;
    }
    while ( v6 );
  }
  return 6 * a3;
}
