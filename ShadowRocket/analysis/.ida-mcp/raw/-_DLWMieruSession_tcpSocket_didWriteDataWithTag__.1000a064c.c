// -[DLWMieruSession tcpSocket:didWriteDataWithTag:] @ 0x1000a064c size=0x194
void __cdecl -[DLWMieruSession tcpSocket:didWriteDataWithTag:](DLWMieruSession *self, SEL a2, id a3, signed __int64 a4)
{
  NSData *v6; // x21
  unsigned __int64 v7; // x20
  NSData *v8; // x21
  NSUInteger v9; // x22
  NSMutableDictionary *v10; // x21
  NSNumber *v11; // x22
  void *v12; // x23
  DLWMuxSessionDelegate *v13; // x21

  v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternPendingWire](self, "trafficPatternPendingWire", a3));
  objc_release(v6);
  if ( v6 )
  {
    v7 = -[DLWMieruSession trafficPatternPendingOffset](self, "trafficPatternPendingOffset");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternPendingWire](self, "trafficPatternPendingWire"));
    v9 = -[NSData length](v8, "length");
    objc_release(v8);
    if ( v7 >= v9 )
    {
      if ( -[DLWMieruSession trafficPatternPendingCompletionDelayed](self, "trafficPatternPendingCompletionDelayed")
        || !-[DLWMieruSession scheduleTrafficPatternWriteDelayIfNeeded](
              self,
              "scheduleTrafficPatternWriteDelayIfNeeded") )
      {
        -[DLWMieruSession completeTrafficPatternPendingWrite](self, "completeTrafficPatternPendingWrite");
      }
      else
      {
        -[DLWMieruSession setTrafficPatternPendingCompletionDelayed:](
          self,
          "setTrafficPatternPendingCompletionDelayed:",
          1);
      }
    }
    else if ( !-[DLWMieruSession scheduleTrafficPatternWriteDelayIfNeeded](
                 self,
                 "scheduleTrafficPatternWriteDelayIfNeeded") )
    {
      -[DLWMieruSession writeNextTrafficPatternWireFragment](self, "writeNextTrafficPatternWireFragment");
    }
  }
  else
  {
    -[DLWMieruSession setWriting:](self, "setWriting:", 0);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
    v11 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", a4));
    v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v11));
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
        v13,
        "muxSession:didWriteDataWithStreamId:",
        self,
        a4);
      objc_release(v13);
    }
    -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
  }
}