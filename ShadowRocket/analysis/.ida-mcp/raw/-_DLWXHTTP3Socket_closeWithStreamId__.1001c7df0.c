// -[DLWXHTTP3Socket closeWithStreamId:] @ 0x1001c7df0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP3Socket closeWithStreamId:](DLWXHTTP3Socket *self, SEL a2, unsigned int a3)
{
  NSNumber *v4; // x19
  NSMutableDictionary *v5; // x22
  void *v6; // x21
  DLWXHTTP3Socket *v7; // x0
  DLWXHTTP3Socket *v8; // x23
  DLWXHTTP3Socket *v9; // x22
  void *v10; // x23
  __int64 v11; // x0
  __int64 v12; // x23
  DLWLogger *v13; // x24
  DLWServer *v14; // x25
  __int64 v15; // x0
  __int64 v16; // x23
  DLWLogger *v17; // x24
  DLWServer *v18; // x25
  NSMutableDictionary *v19; // x20

  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", *(_QWORD *)&a3));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", v4));
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket downloadSocket](self, "downloadSocket"));
    v8 = v7;
    if ( !v7 )
      v7 = self;
    v9 = objc_retain(v7);
    objc_release(v8);
    if ( v9->h3conn )
    {
      if ( ((unsigned int)objc_msgSend(v6, "downloadClosed") & 1) == 0 && objc_msgSend(v6, "downloadId") != (void *)-1LL )
      {
        v10 = objc_msgSend(v6, "downloadId");
        if ( v10 != objc_msgSend(v6, "uploadId") )
        {
          v11 = nghttp3_conn_close_stream(v9->h3conn, objc_msgSend(v6, "downloadId"), 0);
          if ( (_DWORD)v11 )
          {
            if ( byte_100804E10 == 1 )
            {
              v12 = v11;
              v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
              -[DLWLogger log:format:](
                v13,
                "log:format:",
                3,
                CFSTR("xhttp h3 <%@> nghttp3_conn_close_stream returned error: %s"),
                v14,
                nghttp3_strerror(v12));
              objc_release(v14);
              objc_release(v13);
            }
          }
          else
          {
            -[DLWXHTTP3Socket flushEgress](v9, "flushEgress");
          }
        }
      }
    }
    if ( self->h3conn
      && ((unsigned int)objc_msgSend(v6, "uploadClosed") & 1) == 0
      && objc_msgSend(v6, "uploadId") != (void *)-1LL )
    {
      v15 = nghttp3_conn_close_stream(self->h3conn, objc_msgSend(v6, "uploadId"), 0);
      if ( (_DWORD)v15 )
      {
        if ( byte_100804E10 == 1 )
        {
          v16 = v15;
          v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket server](self, "server"));
          -[DLWLogger log:format:](
            v17,
            "log:format:",
            3,
            CFSTR("xhttp h3 <%@> nghttp3_conn_close_stream returned error: %s"),
            v18,
            nghttp3_strerror(v16));
          objc_release(v18);
          objc_release(v17);
        }
      }
      else
      {
        -[DLWXHTTP3Socket flushEgress](self, "flushEgress");
      }
    }
    v19 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket map](self, "map"));
    -[NSMutableDictionary removeObjectForKey:](v19, "removeObjectForKey:", v4);
    objc_release(v19);
    objc_release(v9);
  }
  objc_release(v6);
  objc_release(v4);
}
