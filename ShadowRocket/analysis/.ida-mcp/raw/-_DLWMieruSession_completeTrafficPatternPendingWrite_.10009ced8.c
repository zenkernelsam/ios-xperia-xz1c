// -[DLWMieruSession completeTrafficPatternPendingWrite] @ 0x10009ced8 size=0xfc
void __cdecl -[DLWMieruSession completeTrafficPatternPendingWrite](DLWMieruSession *self, SEL a2)
{
  __int64 v3; // x20
  NSMutableDictionary *v4; // x21
  NSNumber *v5; // x22
  void *v6; // x23
  DLWMuxSessionDelegate *v7; // x21

  v3 = -[DLWMieruSession trafficPatternPendingStreamId](self, "trafficPatternPendingStreamId");
  -[DLWMieruSession setTrafficPatternPendingWire:](self, "setTrafficPatternPendingWire:", 0);
  -[DLWMieruSession setTrafficPatternPendingOffset:](self, "setTrafficPatternPendingOffset:", 0);
  -[DLWMieruSession setTrafficPatternPendingStreamId:](self, "setTrafficPatternPendingStreamId:", 0);
  -[DLWMieruSession setTrafficPatternPendingCompletionDelayed:](self, "setTrafficPatternPendingCompletionDelayed:", 0);
  -[DLWMieruSession setWriting:](self, "setWriting:", 0);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v3));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", v5));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](v7, "muxSession:didWriteDataWithStreamId:", self, v3);
    objc_release(v7);
  }
  -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
}