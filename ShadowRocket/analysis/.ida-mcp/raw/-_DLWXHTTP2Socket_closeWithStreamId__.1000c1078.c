// -[DLWXHTTP2Socket closeWithStreamId:] @ 0x1000c1078
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket closeWithStreamId:](DLWXHTTP2Socket *self, SEL a2, unsigned int a3)
{
  __int64 v4; // x22
  NSNumber *v5; // x19
  NSMutableDictionary *v6; // x23
  NSString *v7; // x21
  DLWXHTTPConfig *v8; // x23
  unsigned int v9; // w24
  NSData *v10; // x23
  NSMutableDictionary *v11; // x20

  if ( self->h2session )
  {
    v4 = *(_QWORD *)&a3;
    v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v5));
    objc_release(v6);
    if ( v7 )
    {
      if ( self->h2session && ((unsigned int)-[NSString uploadClosed](v7, "uploadClosed") & 1) == 0 )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
        v9 = -[DLWXHTTPConfig isPacketUp](v8, "isPacketUp");
        objc_release(v8);
        if ( v9 )
        {
          -[NSString setUploadClosing:](v7, "setUploadClosing:", 1);
          if ( !-[NSString uploadCount](v7, "uploadCount") )
            -[NSString setUploadClosed:](v7, "setUploadClosed:", 1);
        }
        else if ( ((unsigned __int64)-[NSString uploadId](v7, "uploadId") & 0x8000000000000000LL) == 0
               && ((unsigned int)-[NSString uploadClosing](v7, "uploadClosing") & 1) == 0 )
        {
          -[NSString setUploadClosing:](v7, "setUploadClosing:", 1);
          v10 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
          -[DLWXHTTP2Socket submitPayload:withStreamId:flags:](self, "submitPayload:withStreamId:flags:", v10, v4, 1);
          objc_release(v10);
        }
      }
      if ( (unsigned int)-[NSString uploadClosed](v7, "uploadClosed") )
        -[DLWXHTTP2Socket resetDownloadStreamForEntry:](self, "resetDownloadStreamForEntry:", v7);
      if ( (unsigned int)-[NSString isClosed](v7, "isClosed") )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
        -[NSMutableDictionary removeObjectForKey:](v11, "removeObjectForKey:", v5);
        objc_release(v11);
      }
    }
    goto LABEL_18;
  }
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", *(_QWORD *)&a3));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
    -[NSNumber log:format:](v5, "log:format:", 0, CFSTR("xhttp h2 session <%@> is closed"), v7);
LABEL_18:
    objc_release(v7);
    objc_release(v5);
  }
}
