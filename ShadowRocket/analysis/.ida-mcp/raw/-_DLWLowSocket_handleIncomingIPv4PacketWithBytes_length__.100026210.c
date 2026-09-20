// -[DLWLowSocket handleIncomingIPv4PacketWithBytes:length:] @ 0x100026210 size=0x350
bool __cdecl -[DLWLowSocket handleIncomingIPv4PacketWithBytes:length:](
        DLWLowSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  DLWLogger *v5; // x20
  unsigned __int64 v7; // x24
  bool v9; // w19
  int v11; // w8
  unsigned __int64 v12; // x26
  unsigned __int64 v13; // x23
  const char *v14; // x27
  NSMutableSet *v15; // x24
  unsigned int v16; // w25
  unsigned __int64 v17; // x8
  unsigned __int64 v18; // x20
  NSMutableDictionary *v19; // x24
  NSNumber *v20; // x25
  NSData *v21; // x19

  if ( a4 <= 0x13 )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
      -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv4 packet size => %ld"), a4);
LABEL_11:
      v9 = 0;
LABEL_30:
      objc_release(v5);
      return v9;
    }
    return 0;
  }
  v7 = 4LL * (*a3 & 0xF);
  if ( (unsigned int)v7 >= 0x14 && v7 <= a4 )
  {
    v11 = *((unsigned __int8 *)a3 + 9);
    if ( v11 == 6 )
    {
      if ( v7 + 20 > a4 )
      {
        if ( byte_100804E10 == 1 )
        {
          v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv4 tcp packet size => %ld"), a4);
          goto LABEL_11;
        }
        return 0;
      }
    }
    else if ( v11 == 17 )
    {
      v12 = v7 + 8;
      v13 = a4 - (v7 + 8);
      if ( a4 < v7 + 8 )
      {
        if ( byte_100804E10 == 1 )
        {
          v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv4 udp packet size => %ld"), a4);
          goto LABEL_11;
        }
        return 0;
      }
      v14 = &a3[v7];
      if ( *(_WORD *)&a3[v7 + 2] == 256 && *(_WORD *)v14 == 13568 )
      {
        v5 = objc_retainAutoreleasedReturnValue(
               +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                 &OBJC_CLASS___NSData,
                 "dataWithBytesNoCopy:length:freeWhenDone:",
                 a3 + 12,
                 4,
                 0));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket nameservers](self, "nameservers"));
        v16 = (unsigned int)-[NSMutableSet containsObject:](v15, "containsObject:", v5);
        objc_release(v15);
        if ( v16 )
        {
          -[DLWLowSocket parseQueryWithBytes:length:](self, "parseQueryWithBytes:length:", &a3[v12], v13);
LABEL_29:
          v9 = 1;
          goto LABEL_30;
        }
        objc_release(v5);
      }
      v17 = 0xC6A4A7935BD1E995LL
          * ((0xC6A4A7935BD1E995LL
            * ((0xC6A4A7935BD1E995LL
              * ((0xC6A4A7935BD1E995LL * *((unsigned int *)a3 + 3))
               ^ ((0xC6A4A7935BD1E995LL * *((unsigned int *)a3 + 3)) >> 47)))
             ^ 0xB160EA8090F805BALL))
           ^ (0xC6A4A7935BD1E995LL
            * ((0xC6A4A7935BD1E995LL * *(unsigned int *)v14) ^ ((0xC6A4A7935BD1E995LL * *(unsigned int *)v14) >> 47))));
      v18 = (0xC6A4A7935BD1E995LL * (v17 ^ (v17 >> 47))) ^ ((0xC6A4A7935BD1E995LL * (v17 ^ (v17 >> 47))) >> 47);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket smap](self, "smap"));
      v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v18));
      v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v20));
      objc_release(v20);
      objc_release(v19);
      if ( v5 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &a3[v12], v13));
        -[DLWLogger readPayload:](v5, "readPayload:", v21);
        objc_release(v21);
        goto LABEL_29;
      }
    }
    v5 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", a3, a4));
    -[DLWLowSocket writeLocalPacket:](self, "writeLocalPacket:", v5);
    goto LABEL_29;
  }
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 1, CFSTR("lwip incoming invalid ipv4 header size => %ld"), v7);
    goto LABEL_11;
  }
  return 0;
}