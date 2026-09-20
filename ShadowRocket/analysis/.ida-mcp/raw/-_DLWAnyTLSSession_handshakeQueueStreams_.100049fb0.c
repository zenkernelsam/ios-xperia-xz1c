// -[DLWAnyTLSSession handshakeQueueStreams] @ 0x100049fb0 size=0x114
void __cdecl -[DLWAnyTLSSession handshakeQueueStreams](DLWAnyTLSSession *self, SEL a2)
{
  unsigned int flags; // w9
  NSMutableIndexSet *v4; // x20
  NSMutableIndexSet *v5; // x19
  NSMutableIndexSet *v6; // x20
  void *v7; // x21
  DLWMuxSessionDelegate *v8; // x20
  _QWORD v9[5]; // [xsp+8h] [xbp-48h] BYREF

  flags = self->flags;
  if ( (flags & 4) != 0 )
  {
    self->flags = flags | 0x10;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    v7 = -[NSMutableIndexSet firstIndex](v6, "firstIndex");
    objc_release(v6);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didHandshakeWithStreamId:](v8, "muxSession:didHandshakeWithStreamId:", self, v7);
    objc_release(v8);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    v9[0] = _NSConcreteStackBlock;
    v9[1] = 3254779904LL;
    v9[2] = sub_10004A0C4;
    v9[3] = &unk_1007187D0;
    v9[4] = self;
    -[NSMutableIndexSet enumerateIndexesUsingBlock:](v4, "enumerateIndexesUsingBlock:", v9);
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    -[NSMutableIndexSet removeAllIndexes](v5, "removeAllIndexes");
    objc_release(v5);
  }
}