// _nghttp2_outbound_item_free @ 0x1004587f0
void __fastcall nghttp2_outbound_item_free(__int64 a1, __int64 a2)
{
  unsigned int v2; // w8

  if ( a1 )
  {
    v2 = *(unsigned __int8 *)(a1 + 12);
    if ( v2 <= 3 )
    {
      if ( *(unsigned __int8 *)(a1 + 12) <= 1u )
      {
        if ( *(_BYTE *)(a1 + 12) )
          nghttp2_frame_headers_free(a1, a2);
        else
          nghttp2_frame_data_free();
        return;
      }
      if ( v2 == 2 )
      {
        nghttp2_frame_priority_free();
        return;
      }
      if ( v2 == 3 )
      {
        nghttp2_frame_rst_stream_free();
        return;
      }
    }
    else if ( *(unsigned __int8 *)(a1 + 12) <= 5u )
    {
      if ( v2 == 4 )
      {
        nghttp2_frame_settings_free(a1, a2);
        return;
      }
      if ( v2 == 5 )
      {
        nghttp2_frame_push_promise_free(a1, a2);
        return;
      }
    }
    else
    {
      switch ( v2 )
      {
        case 6u:
          nghttp2_frame_ping_free();
          return;
        case 7u:
          nghttp2_frame_goaway_free(a1, a2);
          return;
        case 8u:
          nghttp2_frame_window_update_free();
          return;
      }
    }
    if ( *(_BYTE *)(a1 + 96) )
    {
      switch ( v2 )
      {
        case 0x10u:
          nghttp2_frame_priority_update_free(a1, a2);
          break;
        case 0xCu:
          nghttp2_frame_origin_free(a1, a2);
          break;
        case 0xAu:
          nghttp2_frame_altsvc_free(a1, a2);
          break;
        default:
          sub_1005251C0(a1, a2);
      }
    }
    else
    {
      nghttp2_frame_extension_free();
    }
  }
}
