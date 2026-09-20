// -[DLWHTTP3Session notifyDidReadData:length:userData:] @ 0x100058640 size=0xd4
void __cdecl -[DLWHTTP3Session notifyDidReadData:length:userData:](
        DLWHTTP3Session *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        h2_stream_ctx_t *a5)
{
  NSData *v9; // x21
  DLWMuxSessionDelegate *v10; // x22

  if ( -[DLWHTTPSession grpc](self, "grpc") )
  {
    -[DLWHTTPSession parseGrpc:bytes:length:](self, "parseGrpc:bytes:length:", a5, a3, a4);
  }
  else if ( -[DLWHTTPSession padding](self, "padding") )
  {
    -[DLWHTTPSession parsePadding:bytes:length:](self, "parsePadding:bytes:length:", a5, a3, a4);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
      v10,
      "muxSession:didReadData:withStreamId:",
      self,
      v9,
      a5->var2.var0);
    objc_release(v10);
    objc_release(v9);
  }
}