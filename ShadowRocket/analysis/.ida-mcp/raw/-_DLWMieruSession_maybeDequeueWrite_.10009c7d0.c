// -[DLWMieruSession maybeDequeueWrite] @ 0x10009c7d0 size=0x338
void __cdecl -[DLWMieruSession maybeDequeueWrite](DLWMieruSession *self, SEL a2)
{
  NSMutableArray *v3; // x19
  unsigned int v4; // w21
  NSMutableArray *v5; // x21
  NSMutableArray *v6; // x22
  NSMutableArray *v7; // x21
  NSMutableDictionary *v8; // x21
  NSNumber *v9; // x22
  void *v10; // x0
  void *v11; // x23
  void *v12; // x24
  unsigned int v13; // w25
  void *v14; // x22
  void *v15; // x23
  id v16; // x21
  NSMutableDictionary *v17; // x23
  NSNumber *v18; // x24
  void *v19; // x25
  DLWMuxSessionDelegate *v20; // x23
  NSMutableArray *v21; // x20

  if ( !-[DLWMieruSession closed](self, "closed") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
    if ( -[NSMutableArray count](v3, "count") && !-[DLWMieruSession writing](self, "writing") )
    {
      v4 = -[DLWMieruSession underlayConnected](self, "underlayConnected");
      objc_release(v3);
      if ( !v4 )
        return;
      v3 = 0;
      while ( 1 )
      {
        v5 = v3;
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
        v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](v6, "firstObject"));
        objc_release(v5);
        objc_release(v6);
        if ( !v3 )
          break;
        v7 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
        -[NSMutableArray removeObjectAtIndex:](v7, "removeObjectAtIndex:", 0);
        objc_release(v7);
        v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
        v9 = objc_retainAutoreleasedReturnValue(
               +[NSNumber numberWithUnsignedInt:](
                 &OBJC_CLASS___NSNumber,
                 "numberWithUnsignedInt:",
                 -[NSMutableArray streamId](v3, "streamId")));
        v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v9));
        if ( v10 )
        {
          v11 = v10;
LABEL_13:
          objc_release(v11);
          objc_release(v9);
          objc_release(v8);
LABEL_14:
          v14 = -[NSMutableArray streamId](v3, "streamId");
          v15 = objc_retainAutoreleasedReturnValue(-[NSMutableArray segment](v3, "segment"));
          v16 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession serializeSegment:](self, "serializeSegment:", v15));
          objc_release(v15);
          if ( v16 )
          {
            if ( -[DLWMieruSession udpTransport](self, "udpTransport") )
            {
              if ( -[DLWMieruSession sendUdpPacket:wire:retransmission:](
                     self,
                     "sendUdpPacket:wire:retransmission:",
                     v3,
                     v16,
                     0) )
              {
                v17 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
                v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v14));
                v19 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v17, "objectForKeyedSubscript:", v18));
                objc_release(v19);
                objc_release(v18);
                objc_release(v17);
                if ( v19 )
                {
                  v20 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
                  -[DLWMuxSessionDelegate muxSession:didWriteDataWithStreamId:](
                    v20,
                    "muxSession:didWriteDataWithStreamId:",
                    self,
                    v14);
                  objc_release(v20);
                }
                -[DLWMieruSession maybeDequeueWrite](self, "maybeDequeueWrite");
              }
              else if ( !-[DLWMieruSession closed](self, "closed") )
              {
                v21 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession writeQueue](self, "writeQueue"));
                -[NSMutableArray insertObject:atIndex:](v21, "insertObject:atIndex:", v3, 0);
                objc_release(v21);
              }
            }
            else
            {
              -[DLWMieruSession setWriting:](self, "setWriting:", 1);
              -[DLWMieruSession writeTCPWire:streamId:](self, "writeTCPWire:streamId:", v16, v14);
            }
          }
          else
          {
            -[DLWMuxWindowSession notifyDidCloseWithStreamId:](self, "notifyDidCloseWithStreamId:", v14);
          }
          objc_release(v16);
          break;
        }
        v11 = objc_retainAutoreleasedReturnValue(-[NSMutableArray segment](v3, "segment"));
        if ( (unsigned int)objc_msgSend(v11, "protocolType") == 4 )
          goto LABEL_13;
        v12 = objc_retainAutoreleasedReturnValue(-[NSMutableArray segment](v3, "segment"));
        v13 = (unsigned int)objc_msgSend(v12, "protocolType");
        objc_release(v12);
        objc_release(v11);
        objc_release(v9);
        objc_release(v8);
        if ( v13 == 5 )
          goto LABEL_14;
      }
    }
    objc_release(v3);
  }
}