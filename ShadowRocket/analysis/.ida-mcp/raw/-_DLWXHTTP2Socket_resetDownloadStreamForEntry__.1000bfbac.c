// -[DLWXHTTP2Socket resetDownloadStreamForEntry:] @ 0x1000bfbac
void __cdecl -[DLWXHTTP2Socket resetDownloadStreamForEntry:](DLWXHTTP2Socket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWXHTTP2Socket *v5; // x0
  DLWXHTTP2Socket *v6; // x22
  DLWXHTTP2Socket *v7; // x20
  void *v8; // x22
  __int64 v9; // x0
  __int64 v10; // x22
  DLWLogger *v11; // x23
  NSString *v12; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
  v6 = v5;
  if ( !v5 )
    v5 = self;
  v7 = objc_retain(v5);
  objc_release(v6);
  if ( v7->h2session )
  {
    if ( ((unsigned int)objc_msgSend(v4, "downloadClosed") & 1) == 0
      && ((unsigned __int64)objc_msgSend(v4, "downloadId") & 0x8000000000000000LL) == 0 )
    {
      v8 = objc_msgSend(v4, "downloadId");
      if ( v8 != objc_msgSend(v4, "uploadId") )
      {
        nghttp2_submit_rst_stream(v7->h2session, 0, objc_msgSend(v4, "downloadId"), 0);
        v9 = nghttp2_session_send(v7->h2session);
        if ( (_DWORD)v9 )
        {
          if ( byte_100804E10 == 1 )
          {
            v10 = v9;
            v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v12 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
            -[DLWLogger log:format:](
              v11,
              "log:format:",
              0,
              CFSTR("http2 session <%@> send error: %s"),
              v12,
              nghttp2_strerror(v10));
            objc_release(v12);
            objc_release(v11);
          }
        }
      }
    }
  }
  objc_release(v7);
  objc_release(v4);
}
