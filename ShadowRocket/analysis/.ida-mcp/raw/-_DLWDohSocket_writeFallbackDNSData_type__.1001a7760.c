// -[DLWDohSocket writeFallbackDNSData:type:] @ 0x1001a7760 size=0x21c
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDohSocket writeFallbackDNSData:type:](DLWDohSocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x22
  id v6; // x19
  _BOOL4 v7; // w21
  DLWDNSServer *v8; // x23
  id v9; // x24
  unsigned int v10; // w25
  DLWDNSServer *v11; // x23
  id v12; // x24
  void *v13; // x22
  DLWLogger *v14; // x22
  DLWDNSServer *v15; // x23
  NSString *v16; // x24
  NSMutableIndexSet *v17; // x22
  unsigned __int16 v19; // [xsp+1Eh] [xbp-42h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v6, "length") >= 2 )
  {
    v19 = 0;
    objc_msgSend(v6, "getBytes:length:", &v19, 2);
    v7 = -[DLWDohSocket canFallbackTransportForQueryId:](self, "canFallbackTransportForQueryId:", bswap32(v19) >> 16);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer ECS](v8, "ECS"));
      v10 = (unsigned int)objc_msgSend(v9, "supportsType:", v4);
      objc_release(v9);
      objc_release(v8);
      if ( v10 )
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer ECS](v11, "ECS"));
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "dataByApplyingToDNSMessage:type:", v6, v4));
        objc_release(v6);
        objc_release(v12);
        objc_release(v11);
        v6 = v13;
      }
      if ( byte_100804E10 == 1 )
      {
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v15, "address"));
        -[DLWLogger log:format:](
          v14,
          "log:format:",
          3,
          CFSTR("dns over https <%@> fallback query <%hu> from http/3 to http/2"),
          v16,
          bswap32(v19) >> 16);
        objc_release(v16);
        objc_release(v15);
        objc_release(v14);
      }
      v17 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
      -[NSMutableIndexSet removeIndex:](v17, "removeIndex:", v19);
      objc_release(v17);
      self->flags &= ~0x800u;
      -[DLWDNSBaseSocket setTxPackets:](
        self,
        "setTxPackets:",
        (char *)-[DLWDNSBaseSocket txPackets](self, "txPackets") + 1);
      -[DLWDohSocket writeTCPData:](self, "writeTCPData:", v6);
    }
  }
  else
  {
    LOBYTE(v7) = 0;
  }
  objc_release(v6);
  return v7;
}