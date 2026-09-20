// -[DLWMieruSession closeWithReason:] @ 0x1000a02b0 size=0x2d8
void __cdecl -[DLWMieruSession closeWithReason:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDispatchTimer *v5; // x21
  NSMutableArray *v6; // x21
  NSMutableDictionary *v7; // x21
  NSMutableDictionary *v8; // x21
  DLWChainSocket *v9; // x21
  DLWChainSocket *v10; // x21
  DLWChainSocket *v11; // x21
  DLWDispatchUDPSocket *v12; // x21
  DLWDispatchUDPSocket *v13; // x21
  DLWMuxSessionDelegate *v14; // x21
  NSDictionary *v15; // x23
  NSError *v16; // x22
  NSErrorUserInfoKey v17; // [xsp+8h] [xbp-48h] BYREF
  id v18; // [xsp+10h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  if ( !-[DLWMieruSession closed](self, "closed") )
  {
    -[DLWMieruSession setClosed:](self, "setClosed:", 1);
    -[DLWMieruSession setWriting:](self, "setWriting:", 0);
    -[DLWMieruSession setTrafficPatternPendingWire:](self, "setTrafficPatternPendingWire:", 0);
    -[DLWMieruSession setTrafficPatternPendingOffset:](self, "setTrafficPatternPendingOffset:", 0);
    -[DLWMieruSession setTrafficPatternPendingStreamId:](self, "setTrafficPatternPendingStreamId:", 0);
    -[DLWMieruSession setTrafficPatternPendingCompletionDelayed:](self, "setTrafficPatternPendingCompletionDelayed:", 0);
    self->_closingStreamCount = 0;
    -[DLWMieruSession stopUdpRetransmitTimer](self, "stopUdpRetransmitTimer");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession trafficPatternWriteTimer](self, "trafficPatternWriteTimer"));
    -[DLWDispatchTimer stop](v5, "stop");
    objc_release(v5);
    -[DLWMieruSession setTrafficPatternWriteTimer:](self, "setTrafficPatternWriteTimer:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
    -[NSMutableArray removeAllObjects](v6, "removeAllObjects");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
    -[NSMutableDictionary removeAllObjects](v7, "removeAllObjects");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession protocolStreams](self, "protocolStreams"));
    -[NSMutableDictionary removeAllObjects](v8, "removeAllObjects");
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v10, "setDelegate:", 0);
      objc_release(v10);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession socket](self, "socket"));
      -[DLWChainSocket teardown](v11, "teardown");
      objc_release(v11);
      -[DLWMieruSession setSocket:](self, "setSocket:", 0);
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpSocket](self, "udpSocket"));
      -[DLWMieruSession setUdpSocket:](self, "setUdpSocket:", 0);
      -[DLWDispatchUDPSocket setDelegate:](v13, "setDelegate:", 0);
      objc_release(v13);
    }
    v14 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    if ( v14 )
    {
      if ( objc_msgSend(v4, "length") )
      {
        v17 = NSLocalizedDescriptionKey;
        v18 = v4;
        v15 = objc_retainAutoreleasedReturnValue(
                +[NSDictionary dictionaryWithObjects:forKeys:count:](
                  &OBJC_CLASS___NSDictionary,
                  "dictionaryWithObjects:forKeys:count:",
                  &v18,
                  &v17,
                  1));
        v16 = objc_retainAutoreleasedReturnValue(
                +[NSError errorWithDomain:code:userInfo:](
                  &OBJC_CLASS___NSError,
                  "errorWithDomain:code:userInfo:",
                  CFSTR("DLWMieruSessionError"),
                  1,
                  v15));
        objc_release(v15);
      }
      else
      {
        v16 = 0;
      }
      -[DLWMuxSessionDelegate muxSessionDidDisconnect:withError:](v14, "muxSessionDidDisconnect:withError:", self, v16);
      objc_release(v16);
    }
    objc_release(v14);
  }
  objc_release(v4);
}