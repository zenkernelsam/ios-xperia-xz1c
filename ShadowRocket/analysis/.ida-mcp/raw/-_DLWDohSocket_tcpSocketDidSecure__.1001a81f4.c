// -[DLWDohSocket tcpSocketDidSecure:] @ 0x1001a81f4 size=0x244
void __cdecl -[DLWDohSocket tcpSocketDidSecure:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *v5; // x21
  void *v6; // x22
  NSMutableArray *v7; // x21
  void *v8; // x22
  NSMutableArray *v9; // x21
  id v10; // x21
  void *v11; // x0
  void *v12; // x22
  __int64 v13; // x23
  void *v14; // x24
  __int128 v15; // [xsp+0h] [xbp-120h] BYREF
  __int128 v16; // [xsp+10h] [xbp-110h]
  __int128 v17; // [xsp+20h] [xbp-100h]
  __int128 v18; // [xsp+30h] [xbp-F0h]
  void *v19; // [xsp+48h] [xbp-D8h] BYREF
  _BYTE v20[128]; // [xsp+50h] [xbp-D0h] BYREF
  __int64 v21; // [xsp+D0h] [xbp-50h] BYREF

  v4 = objc_retain(a3);
  if ( (self->flags & 4) != 0 )
  {
    nghttp2_session_callbacks_new(&v19);
    nghttp2_session_callbacks_set_on_header_callback((__int64)v19, (__int64)sub_1001A5AE0);
    nghttp2_session_callbacks_set_on_data_chunk_recv_callback((__int64)v19, (__int64)sub_1001A5F5C);
    nghttp2_session_callbacks_set_on_stream_close_callback((__int64)v19, (__int64)sub_1001A60B8);
    nghttp2_session_callbacks_set_send_callback(v19, (__int64)sub_1001A8438);
    nghttp2_session_client_new(&self->session, (__int64)v19, (__int64)self);
    nghttp2_session_callbacks_del(v19);
    v21 = 2;
    nghttp2_submit_settings(self->session, 0, &v21, 1);
    nghttp2_session_send(self->session);
    -[DLWDohSocket startPingTimer](self, "startPingTimer");
  }
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
  -[DLWDohSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
  v6 = -[NSMutableArray count](v5, "count");
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    v8 = -[NSMutableArray copy](v7, "copy");
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pendings](self, "pendings"));
    -[NSMutableArray removeAllObjects](v9, "removeAllObjects");
    objc_release(v9);
    v17 = 0u;
    v18 = 0u;
    v15 = 0u;
    v16 = 0u;
    v10 = objc_retain(v8);
    v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v15, v20, 16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v16;
      do
      {
        v14 = 0;
        do
        {
          if ( *(_QWORD *)v16 != v13 )
            objc_enumerationMutation(v10);
          -[DLWDohSocket submitRequest:](
            self,
            "submitRequest:",
            *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v14),
            (_QWORD)v15);
          v14 = (char *)v14 + 1;
        }
        while ( v12 != v14 );
        v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v15, v20, 16);
      }
      while ( v12 );
    }
    objc_release(v10);
    objc_release(v10);
  }
  objc_release(v4);
}