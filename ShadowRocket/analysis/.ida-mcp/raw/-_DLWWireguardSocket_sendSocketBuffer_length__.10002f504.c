// -[DLWWireguardSocket sendSocketBuffer:length:] @ 0x10002f504
void __cdecl -[DLWWireguardSocket sendSocketBuffer:length:](
        DLWWireguardSocket *self,
        SEL a2,
        char *a3,
        unsigned __int64 a4)
{
  unsigned __int64 v4; // x20
  DLWLogger *v6; // x21
  NSString *v7; // x22
  DLWAmneziaWGObfuscator *awg; // x0
  signed __int64 v10; // x0
  __int16 reserved; // w9
  DLWLogger *v12; // x20
  NSString *v13; // x21
  DLWLogger *v14; // x0
  NSData *v15; // x20
  DLWRelaySocket *v16; // x21
  NSString *v17; // x22
  DLWDispatchTimer *v18; // x19
  DLWNetworkUsage *v19; // x19
  void *v20; // x0
  DLWLogger *v21; // x21
  NSString *v22; // x22
  DLWDispatchTimer *v23; // x19
  _QWORD v24[5]; // [xsp+10h] [xbp-50h] BYREF
  unsigned __int64 v25; // [xsp+38h] [xbp-28h] BYREF

  v4 = a4;
  v25 = a4;
  if ( a4 < 0x801 )
  {
    if ( self->awg )
    {
      if ( tunnel_packet_is_handshake_initiation((__int64)self->tunnel, (__int64)a3, a4) )
      {
        awg = self->awg;
        v24[0] = _NSConcreteStackBlock;
        v24[1] = 3254779904LL;
        v24[2] = sub_10002F8B0;
        v24[3] = &unk_1007191B0;
        v24[4] = self;
        -[DLWAmneziaWGObfuscator generatePacketWithBlock:](awg, "generatePacketWithBlock:", v24);
      }
      v10 = -[DLWAmneziaWGObfuscator obfsBuffer:length:capacity:](
              self->awg,
              "obfsBuffer:length:capacity:",
              a3,
              v4,
              2048);
      if ( (v10 & 0x8000000000000000LL) == 0 )
      {
        v25 = v10;
        v4 = v10;
        goto LABEL_18;
      }
      if ( byte_100804E10 == 1 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v22 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v21, "log:format:", 0, CFSTR("wireguard <%@> obfs output oversized => %ld"), v22, v4);
        objc_release(v22);
        v14 = v21;
        goto LABEL_22;
      }
    }
    else
    {
      if ( a4 >= 5 && self->reserved )
      {
        reserved = self->reserved;
        a3[3] = BYTE2(self->reserved);
        *(_WORD *)(a3 + 1) = reserved;
      }
      if ( !self->wgobfs )
        goto LABEL_18;
      if ( !(unsigned int)wgobfs_obfs_payload((int)a3, (int)&v25, (int)self + 186) )
      {
        v23 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
        -[DLWDispatchTimer startAfter:](v23, "startAfter:", 30000000000LL);
        v20 = v23;
        goto LABEL_19;
      }
      v4 = v25;
      if ( v25 < 0x821 )
      {
LABEL_18:
        v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", a3, v4));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket socket](self, "socket"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket host](self, "host"));
        -[DLWRelaySocket writePayload:host:port:](
          v16,
          "writePayload:host:port:",
          v15,
          v17,
          -[DLWWireguardSocket port](self, "port"));
        objc_release(v17);
        objc_release(v16);
        v18 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket idleTimer](self, "idleTimer"));
        -[DLWDispatchTimer startAfter:](v18, "startAfter:", 30000000000LL);
        objc_release(v18);
        v19 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxyOutBytes:](v19, "proxyOutBytes:", -[NSData length](v15, "length"));
        objc_release(v19);
        v20 = v15;
LABEL_19:
        objc_release(v20);
        return;
      }
      if ( byte_100804E10 == 1 )
      {
        v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](v12, "log:format:", 0, CFSTR("wireguard <%@> obfs output oversized => %ld"), v13, v25);
        objc_release(v13);
        v14 = v12;
LABEL_22:
        objc_release(v14);
      }
    }
    -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("obfs output oversized"));
    return;
  }
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", a3));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("wireguard <%@> send output oversized => %ld"), v7, v4);
    objc_release(v7);
    objc_release(v6);
  }
  -[DLWWireguardSocket closeWithReason:](self, "closeWithReason:", CFSTR("send output oversized"));
}
