// -[DLWLowSocket handleIncomingIPv6PacketWithBytes:length:] @ 0x100026560 size=0x2a4
bool __cdecl -[DLWLowSocket handleIncomingIPv6PacketWithBytes:length:](
        DLWLowSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  DLWLogger *v5; // x22
  bool v6; // w19
  int v9; // w8
  __int64 v10; // x2
  __int64 v11; // x1
  NSMutableSet *v12; // x23
  unsigned int v13; // w24
  __int64 v14; // x22
  NSMutableDictionary *v15; // x23
  NSNumber *v16; // x24
  NSData *v17; // x19

  if ( a4 <= 0x27 )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
      -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv6 packet size => %ld"), a4);
LABEL_4:
      v6 = 0;
LABEL_24:
      objc_release(v5);
      return v6;
    }
    return 0;
  }
  v9 = *((unsigned __int8 *)a3 + 6);
  if ( v9 == 17 )
  {
    if ( a4 <= 0x2F )
    {
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv6 udp packet size => %ld"), a4);
        goto LABEL_4;
      }
      return 0;
    }
    v10 = *((unsigned __int16 *)a3 + 21);
    v11 = *((unsigned __int16 *)a3 + 20);
    if ( (_DWORD)v10 == 256 )
    {
      if ( (_DWORD)v11 == 13568 )
      {
        v5 = objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 a3 + 8,
                 16,
                 0));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
        v13 = (unsigned int)-[NSMutableSet containsObject:](v12, "containsObject:", v5);
        objc_release(v12);
        if ( v13 )
        {
          -[DLWLowSocket parseQueryWithBytes:length:](self, "parseQueryWithBytes:length:", a3 + 48, a4 - 48);
LABEL_23:
          v6 = 1;
          goto LABEL_24;
        }
        objc_release(v5);
        v11 = *((unsigned __int16 *)a3 + 20);
        v10 = *((unsigned __int16 *)a3 + 21);
      }
      else
      {
        v10 = 256;
      }
    }
    v14 = sub_100023F40(a3 + 8, v11, v10);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket smap](self, "smap"));
    v16 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v14));
    v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v16));
    objc_release(v16);
    objc_release(v15);
    if ( v5 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3 + 48, a4 - 48));
      -[DLWLogger readPayload:](v5, "readPayload:", v17);
      objc_release(v17);
      goto LABEL_23;
    }
LABEL_22:
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", a3, a4));
    -[DLWLowSocket writeLocalPacket6:](self, "writeLocalPacket6:", v5);
    goto LABEL_23;
  }
  if ( a4 > 0x3B || v9 != 6 )
    goto LABEL_22;
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv6 tcp packet size => %ld"), a4);
    goto LABEL_4;
  }
  return 0;
}