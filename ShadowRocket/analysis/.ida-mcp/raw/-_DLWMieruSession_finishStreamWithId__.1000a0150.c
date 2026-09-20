// -[DLWMieruSession finishStreamWithId:] @ 0x1000a0150 size=0xb0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession finishStreamWithId:](DLWMieruSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x21
  id v5; // x20
  DLWMuxSessionDelegate *v6; // x22
  objc_super v7; // [xsp+0h] [xbp-30h] BYREF

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession removeStreamWithId:](self, "removeStreamWithId:"));
  if ( (unsigned int)objc_msgSend(v5, "closing") )
  {
    -[DLWMieruSession markStreamFinishedClosing:](self, "markStreamFinishedClosing:", v5);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didFinishClosingStreamId:](v6, "muxSession:didFinishClosingStreamId:", self, v3);
    objc_release(v6);
  }
  else
  {
    v7.receiver = self;
    v7.super_class = (Class)&OBJC_CLASS___DLWMieruSession;
    -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v7, "notifyDidCloseWithStreamId:", v3);
  }
  -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
  objc_release(v5);
}