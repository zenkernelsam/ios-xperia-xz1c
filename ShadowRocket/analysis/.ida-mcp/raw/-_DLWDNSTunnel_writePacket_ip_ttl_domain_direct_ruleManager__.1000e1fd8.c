// -[DLWDNSTunnel writePacket:ip:ttl:domain:direct:ruleManager:] @ 0x1000e1fd8 size=0x16c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel writePacket:ip:ttl:domain:direct:ruleManager:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        id a6,
        bool a7,
        id a8)
{
  _BOOL4 v9; // w25
  __int64 v11; // x23
  id v14; // x19
  id v15; // x24
  id v16; // x21
  void *v17; // x22
  __int64 v18; // x3
  id v19; // x25
  DLWLogger *v20; // x23

  v9 = a7;
  v11 = a5;
  v14 = objc_retain(a3);
  v15 = objc_retain(a4);
  v16 = objc_retain(a6);
  if ( v9 )
  {
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(a8, "ruleOfIp:resolved:", v15, 1));
    objc_msgSend(v17, "maybeVpnWithHost:", v16);
    if ( (unsigned int)objc_msgSend(v17, "isVpn") )
    {
      if ( (unsigned int)objc_msgSend(v15, "containsString:", CFSTR(":")) )
        v18 = 28;
      else
        v18 = 1;
      v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dummyIpRecordForName:type:](self, "dummyIpRecordForName:type:", v16, v18));
      objc_release(v15);
      if ( byte_100804E10 == 1 )
      {
        v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v20, "log:format:", 3, CFSTR("utun response dummy ip => %@ response => %@"), v16, v19);
        objc_release(v20);
      }
      v11 = 6;
    }
    else
    {
      v19 = v15;
    }
    objc_release(v17);
    v15 = v19;
  }
  -[DLWDNSTunnel writePacket:ip:ttl:](self, "writePacket:ip:ttl:", v14, v15, v11);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
}