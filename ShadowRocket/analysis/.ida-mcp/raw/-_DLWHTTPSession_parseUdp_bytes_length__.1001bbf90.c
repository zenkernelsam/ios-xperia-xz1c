// -[DLWHTTPSession parseUdp:bytes:length:] @ 0x1001bbf90 size=0x130
void __cdecl -[DLWHTTPSession parseUdp:bytes:length:](
        DLWHTTPSession *self,
        SEL a2,
        h2_stream_ctx_t *a3,
        const char *a4,
        unsigned __int64 a5)
{
  NSMutableData *udpData; // x0
  NSMutableData *v9; // x0
  NSMutableData *v10; // x8
  unsigned int *v11; // x21
  __int64 v12; // x22
  __int64 v13; // x23
  NSData *v14; // x21
  DLWMuxSessionDelegate *v15; // x20

  udpData = self->udpData;
  if ( !udpData )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data", a3));
    v10 = self->udpData;
    self->udpData = v9;
    objc_release(v10);
    udpData = self->udpData;
  }
  -[NSMutableData appendBytes:length:](udpData, "appendBytes:length:", a4, a5);
  if ( -[NSMutableData length](self->udpData, "length") >= 0x28 )
  {
    v11 = -[NSMutableData mutableBytes](self->udpData, "mutableBytes");
    v12 = bswap32(*v11);
    if ( -[NSMutableData length](self->udpData, "length") >= (unsigned int)(v12 + 4) )
    {
      v13 = v11[9];
      v14 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v11 + 10, v12));
      -[NSMutableData replaceBytesInRange:withBytes:length:](
        self->udpData,
        "replaceBytesInRange:withBytes:length:",
        0,
        (unsigned int)(v12 + 4),
        0,
        0);
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
        v15,
        "muxSession:didReadData:withStreamId:",
        self,
        v14,
        v13);
      objc_release(v15);
      objc_release(v14);
    }
  }
}