// -[DLWXHTTP2Socket openPacketWithStreamId:] @ 0x1000c0358
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWXHTTP2Socket openPacketWithStreamId:](DLWXHTTP2Socket *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x21
  DLWXHTTPMapEntry *v6; // x20
  DLWXHTTPConfig *v7; // x22
  id v8; // x23
  NSMutableDictionary *v9; // x22
  NSNumber *v10; // x21
  DLWXHTTP2Socket *v11; // x0
  DLWXHTTP2Socket *v12; // x21
  DLWXHTTP2Socket *v13; // x19
  unsigned __int8 v14; // w21

  if ( !self->h2session )
    return 0;
  v3 = *(_QWORD *)&a3;
  if ( -[DLWXHTTPSocket closed](self, "closed") )
    return 0;
  -[DLWXHTTPSocket setReuseTimes:](self, "setReuseTimes:", -[DLWXHTTPSocket reuseTimes](self, "reuseTimes") + 1);
  v6 = -[DLWXHTTPMapEntry initWithStreamId:](objc_alloc(&OBJC_CLASS___DLWXHTTPMapEntry), "initWithStreamId:", v3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig generateSessionId](v7, "generateSessionId"));
  -[DLWXHTTPMapEntry setUuid:](v6, "setUuid:", v8);
  objc_release(v8);
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket map](self, "map"));
  v10 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v9, "setObject:forKeyedSubscript:", v6, v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP2Socket downloadSocket](self, "downloadSocket"));
  v12 = v11;
  if ( !v11 )
    v11 = self;
  v13 = objc_retain(v11);
  objc_release(v12);
  v14 = -[DLWXHTTP2Socket submitDownloadRequestForEntry:](v13, "submitDownloadRequestForEntry:", v6);
  objc_release(v13);
  objc_release(v6);
  return v14;
}
