// -[DLWXHTTP1Socket parseHTTPBody:length:] @ 0x1000c8268
void __cdecl -[DLWXHTTP1Socket parseHTTPBody:length:](
        DLWXHTTP1Socket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  NSData *v7; // x20
  DLWXHTTPSession *v8; // x21
  DLWMuxSessionDelegate *v9; // x22
  DLWXHTTPSession *v10; // x23

  if ( !-[DLWXHTTPSocket closed](self, "closed") )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, a4));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](v8, "delegate"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket session](self, "session"));
    -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
      v9,
      "muxSession:didReadData:withStreamId:",
      v10,
      v7,
      -[DLWXHTTPSocket streamId](self, "streamId"));
    objc_release(v10);
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
  }
}
