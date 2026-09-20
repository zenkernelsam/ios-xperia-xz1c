// -[DLWTailscaleSocket handleQuad100DNSPacket:] @ 0x1001393fc
bool __cdecl -[DLWTailscaleSocket handleQuad100DNSPacket:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  _BYTE *v5; // x0
  _BYTE *v6; // x20
  __int64 v7; // x22
  _BYTE *v8; // x25
  char *v9; // x23
  const char *v10; // x2
  NSString *v11; // x22
  DLWLogger *v12; // x20
  __int64 v13; // x24
  __CFString *v14; // x22
  NSData *v15; // x23
  id v16; // x21
  DLWLogger *v17; // x0
  DLWLogger *v18; // x25
  const __CFString *v19; // x8
  id v20; // x24
  DLWPacketTunnelProvider *v21; // x25
  bool v22; // w20
  int *v24; // x0
  __int64 v25; // [xsp+0h] [xbp-520h]
  _OWORD v26[5]; // [xsp+20h] [xbp-500h] BYREF
  _OWORD v27[5]; // [xsp+70h] [xbp-4B0h] BYREF
  _BYTE v28[1026]; // [xsp+C0h] [xbp-460h] BYREF
  unsigned __int16 v29; // [xsp+4C2h] [xbp-5Eh]

  v4 = objc_retain(a3);
  if ( (unsigned __int64)objc_msgSend(v4, "length") >= 0x1C )
  {
    v5 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
    if ( v5[9] == 17 )
    {
      v6 = v5;
      v7 = 4LL * (*v5 & 0xF);
      if ( (unsigned __int64)objc_msgSend(v4, "length") >= v7 + 8 )
      {
        v8 = &v6[v7];
        if ( *(_WORD *)&v6[v7 + 2] == 13568 )
        {
          v9 = (char *)objc_msgSend(v4, "length") - v7 - 8;
          if ( (sub_1000A2840(v8 + 8, v9, v27) & 0x80000000) != 0 )
          {
            if ( byte_100804E10 == 1 )
            {
              v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v24 = __error();
              -[DLWLogger log:format:](
                v12,
                "log:format:",
                0,
                CFSTR("tailscale: Quad100 DNS parse failed: %s"),
                strerror(*v24));
LABEL_25:
              objc_release(v12);
            }
          }
          else
          {
            v26[2] = v27[2];
            v26[3] = v27[3];
            v26[4] = v27[4];
            v26[0] = v27[0];
            v26[1] = v27[1];
            if ( -[DLWLowSocket parseRecord:record:section:](self, "parseRecord:record:section:", v26, v28, 0) )
            {
              if ( v28[0] )
                v10 = v28;
              else
                v10 = ".";
              v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v10));
              v12 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v11, "lowercaseString"));
              objc_release(v11);
              v13 = v29;
              v14 = (__CFString *)objc_retainAutoreleasedReturnValue(
                                    -[DLWTailscaleSocket magicDNSAddressForName:type:](
                                      self,
                                      "magicDNSAddressForName:type:",
                                      v12,
                                      v29));
              v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v8 + 8, v9));
              v16 = objc_retainAutoreleasedReturnValue(
                      -[DLWTailscaleSocket dnsAnswerWithQueryPayload:ip:ttl:](
                        self,
                        "dnsAnswerWithQueryPayload:ip:ttl:",
                        v15,
                        v14,
                        60));
              if ( objc_msgSend(v16, "length") )
              {
                if ( byte_100804E10 == 1 )
                {
                  v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                  v18 = v17;
                  v19 = CFSTR("<empty>");
                  if ( v14 )
                    v19 = v14;
                  -[DLWLogger log:format:](
                    v17,
                    "log:format:",
                    3,
                    CFSTR("tailscale: Quad100 DNS response %@ type => %u ip => %@"),
                    v12,
                    v13,
                    v19);
                  objc_release(v18);
                }
                v20 = objc_retainAutoreleasedReturnValue(
                        +[DLWUdpSocket packetWithHeader:data:](
                          &OBJC_CLASS___DLWUdpSocket,
                          "packetWithHeader:data:",
                          v4,
                          v16));
                if ( objc_msgSend(v20, "length") )
                {
                  v21 = objc_retainAutoreleasedReturnValue(
                          +[DLWPacketTunnelProvider sharedInstance](
                            &OBJC_CLASS___DLWPacketTunnelProvider,
                            "sharedInstance"));
                  -[DLWPacketTunnelProvider writePacket:](v21, "writePacket:", v20);
                  objc_release(v21);
                }
                objc_release(v20);
              }
              objc_release(v16);
              objc_release(v15);
              objc_release(v14);
              goto LABEL_25;
            }
            if ( byte_100804E10 == 1 )
            {
              v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("tailscale: Quad100 DNS query parse failed"), v25);
              goto LABEL_25;
            }
          }
          v22 = 1;
          goto LABEL_20;
        }
      }
    }
  }
  v22 = 0;
LABEL_20:
  objc_release(v4);
  return v22;
}
