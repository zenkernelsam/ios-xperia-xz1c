// -[DLWAnyTLSSession handleFrameWithZero:] @ 0x10004afe0 size=0x148
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWAnyTLSSession handleFrameWithZero:](DLWAnyTLSSession *self, SEL a2, bool a3)
{
  int cmd; // w8
  DLWAnyTLSWritePacket *currentWrite; // x0
  DLWMuxSessionDelegate *v6; // x20
  DLWLogger *v7; // x20
  NSString *v8; // x21

  cmd = self->cmd;
  if ( cmd == 8 )
  {
    -[DLWAnyTLSSession sendHeartResponse](self, "sendHeartResponse", a3);
  }
  else if ( cmd == 3 )
  {
    currentWrite = self->currentWrite;
    self->currentWrite = 0;
    objc_release(currentWrite);
    -[NSMutableArray removeAllObjects](self->writeQueue, "removeAllObjects");
    self->flags = self->flags & 0xFFFFFC7F | 0x80;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didDisconnectWithStreamId:](
      v6,
      "muxSession:didDisconnectWithStreamId:",
      self,
      self->streamId);
    objc_release(v6);
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("anytls session <%@> stream %u received FIN"),
        v8,
        self->streamId);
      objc_release(v8);
      objc_release(v7);
    }
  }
}