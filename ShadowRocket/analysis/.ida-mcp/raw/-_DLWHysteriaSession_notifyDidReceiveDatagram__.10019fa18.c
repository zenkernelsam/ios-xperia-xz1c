// -[DLWHysteriaSession notifyDidReceiveDatagram:] @ 0x10019fa18 size=0x23c
void __cdecl -[DLWHysteriaSession notifyDidReceiveDatagram:](DLWHysteriaSession *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x20
  NSString *v7; // x0
  NSMutableDictionary *v8; // x22
  NSNumber *v9; // x23
  void *v10; // x23
  NSMutableDictionary *v11; // x24
  NSNumber *v12; // x25
  _DWORD *v13; // x22
  DLWLogger *v14; // x24
  NSString *v15; // x20
  unsigned int v16; // [xsp+1Ch] [xbp-44h] BYREF

  v4 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v4, "length") > 3 )
  {
    v16 = 0;
    objc_msgSend(v4, "getBytes:length:", &v16, 4);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
    v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v16));
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v8, "objectForKeyedSubscript:", v9));
    objc_release(v9);
    objc_release(v8);
    if ( !v5 )
    {
LABEL_11:
      objc_release(v5);
      goto LABEL_12;
    }
    v10 = -[DLWLogger unsignedIntValue](v5, "unsignedIntValue");
    v11 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v10));
    v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v12));
    objc_release(v12);
    objc_release(v11);
    if ( v13[2] == v16 )
    {
      -[DLWMuxWindowSession notifyDidReceiveDatagram:streamId:](self, "notifyDidReceiveDatagram:streamId:", v4, v10);
    }
    else if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v14,
        "log:format:",
        0,
        CFSTR("hysteria session <%@> receive dismatch datagram stream id => %u session id => %u"),
        v15,
        v10,
        bswap32(v16));
      objc_release(v15);
      objc_release(v14);
    }
    v7 = (NSString *)v13;
LABEL_10:
    objc_release(v7);
    goto LABEL_11;
  }
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      1,
      CFSTR("hysteria session <%@> received undersized datagram: %lu bytes"),
      v6,
      objc_msgSend(v4, "length"));
    v7 = v6;
    goto LABEL_10;
  }
LABEL_12:
  objc_release(v4);
}