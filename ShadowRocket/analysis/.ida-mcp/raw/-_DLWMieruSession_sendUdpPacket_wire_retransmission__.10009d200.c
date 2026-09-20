// -[DLWMieruSession sendUdpPacket:wire:retransmission:] @ 0x10009d200 size=0x338
bool __cdecl -[DLWMieruSession sendUdpPacket:wire:retransmission:](
        DLWMieruSession *self,
        SEL a2,
        id a3,
        id a4,
        bool a5)
{
  id v8; // x19
  id v9; // x0
  void *v10; // x20
  DLWLogger *v11; // x22
  NSString *v12; // x23
  bool v13; // w21
  NSMutableDictionary *v15; // x24
  NSNumber *v16; // x25
  void *v17; // x23
  void *v18; // x24
  unsigned int v19; // w25
  void *v20; // x24
  void *v21; // x24
  void *v22; // x24
  void *v23; // x26
  NSNumber *v24; // x25
  double Current; // d8
  double v26; // d0
  double v27; // d1
  double v28; // d0
  double v29; // d0
  double v30; // d0
  DLWNetworkUsage *v31; // x21

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = v9;
  if ( !v9 || (unsigned __int64)objc_msgSend(v9, "length") >= 0x10000 )
  {
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        3,
        CFSTR("mieru session <%@> udp packet too large => %lu"),
        v12,
        objc_msgSend(v10, "length"));
      objc_release(v12);
      objc_release(v11);
    }
    -[DLWMuxWindowSession notifyDidCloseWithStreamId:](
      self,
      "notifyDidCloseWithStreamId:",
      objc_msgSend(v8, "streamId"));
    goto LABEL_6;
  }
  if ( !-[DLWMieruSession sendUdpWireData:](self, "sendUdpWireData:", v10) )
  {
LABEL_6:
    v13 = 0;
    goto LABEL_7;
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession streams](self, "streams"));
  v16 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithUnsignedInt:](
            &OBJC_CLASS___NSNumber,
            "numberWithUnsignedInt:",
            objc_msgSend(v8, "streamId")));
  v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v16));
  objc_release(v16);
  objc_release(v15);
  if ( v17 )
  {
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "segment"));
    v19 = -[DLWMieruSession isUdpAckableProtocol:](self, "isUdpAckableProtocol:", objc_msgSend(v18, "protocolType"));
    objc_release(v18);
    if ( v19 )
    {
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "sendBuffer"));
      objc_release(v20);
      if ( !v20 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
        objc_msgSend(v17, "setSendBuffer:", v21);
        objc_release(v21);
      }
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "sendBuffer"));
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "segment"));
      v24 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithUnsignedInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithUnsignedInt:",
                objc_msgSend(v23, "seq")));
      objc_msgSend(v22, "setObject:forKeyedSubscript:", v8, v24);
      objc_release(v24);
      objc_release(v23);
      objc_release(v22);
      Current = CFAbsoluteTimeGetCurrent();
      objc_msgSend(v8, "setTxCount:", (char *)objc_msgSend(v8, "txCount") + 1);
      objc_msgSend(v8, "rto");
      v27 = v26;
      v28 = 0.5;
      if ( v27 > 0.0 )
      {
        objc_msgSend(v8, "rto", 0.5);
        v28 = fmin(v29 + v29, 8.0);
      }
      objc_msgSend(v8, "setRto:", v28);
      objc_msgSend(v8, "rto");
      objc_msgSend(v8, "setNextTxTime:", Current + v30);
      if ( !a5 )
      {
        objc_msgSend(v8, "nextTxTime");
        -[DLWMieruSession scheduleUdpRetransmitTimerAtTime:allowLater:](
          self,
          "scheduleUdpRetransmitTimerAtTime:allowLater:",
          0);
      }
    }
  }
  v31 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  -[DLWNetworkUsage proxyOutBytes:](v31, "proxyOutBytes:", objc_msgSend(v10, "length"));
  objc_release(v31);
  objc_release(v17);
  v13 = 1;
LABEL_7:
  objc_release(v10);
  objc_release(v8);
  return v13;
}