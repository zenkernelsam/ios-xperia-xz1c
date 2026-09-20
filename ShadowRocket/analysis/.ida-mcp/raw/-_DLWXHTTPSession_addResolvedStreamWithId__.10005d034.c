// -[DLWXHTTPSession addResolvedStreamWithId:] @ 0x10005d034 size=0x2dc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTPSession addResolvedStreamWithId:](DLWXHTTPSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  DLWXHTTPConfig *v5; // x19
  unsigned __int8 v6; // w22
  DLWXHTTP1Socket *v7; // x0
  DLWXHTTP1Socket *v8; // x19
  NSMutableIndexSet *v9; // x22
  NSMutableIndexSet *v10; // x19
  NSMutableDictionary *v11; // x22
  NSNumber *v12; // x23
  DLWMuxSessionDelegate *v13; // x22
  DLWXHTTPConfig *v14; // x23
  DLWLogger *v15; // x22
  DLWXHTTPConfig *v16; // x23

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
  v6 = -[DLWXHTTPConfig httpVersion](v5, "httpVersion");
  objc_release(v5);
  if ( (v6 & 0xFE) != 2 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    -[NSMutableIndexSet addIndex:](v10, "addIndex:", (unsigned int)v3);
    objc_release(v10);
    v8 = -[DLWXHTTP1Socket initWithSession:streamId:](
           objc_alloc(&OBJC_CLASS___DLWXHTTP1Socket),
           "initWithSession:streamId:",
           self,
           v3);
    if ( -[DLWXHTTP1Socket start](v8, "start") )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession map](self, "map"));
      v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v11, "setObject:forKeyedSubscript:", v8, v12);
      objc_release(v12);
      objc_release(v11);
      goto LABEL_7;
    }
    if ( byte_100804E10 == 1 )
      goto LABEL_12;
    goto LABEL_13;
  }
  v7 = (DLWXHTTP1Socket *)objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession socketWithStreamId:](self, "socketWithStreamId:", v3));
  v8 = v7;
  if ( !v7 )
  {
    if ( byte_100804E10 == 1 )
    {
LABEL_12:
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        3,
        CFSTR("xhttp http %u session fail to start <%u>"),
        -[DLWXHTTPConfig httpVersion](v16, "httpVersion"),
        v3);
      objc_release(v16);
      objc_release(v15);
    }
LABEL_13:
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
      v13,
      "muxSession:didDisconnectWithStreamId:",
      self,
      v3);
    goto LABEL_15;
  }
  if ( !-[DLWXHTTPSocket handshaked](v7, "handshaked") )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    -[DLWMuxSessionDelegate addIndex:](v13, "addIndex:", (unsigned int)v3);
    goto LABEL_15;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  -[NSMutableIndexSet addIndex:](v9, "addIndex:", (unsigned int)v3);
  objc_release(v9);
  -[DLWXHTTP1Socket openWithStreamId:](v8, "openWithStreamId:", v3);
LABEL_7:
  if ( byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](self, "config"));
    -[DLWMuxSessionDelegate log:format:](
      v13,
      "log:format:",
      3,
      CFSTR("xhttp http %u session start <%u> total => %ld"),
      -[DLWXHTTPConfig httpVersion](v14, "httpVersion"),
      v3,
      -[DLWXHTTPSession total](self, "total"));
    objc_release(v14);
LABEL_15:
    objc_release(v13);
  }
  objc_release(v8);
}