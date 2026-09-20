// -[DLWWireguardSocket doReadData:] @ 0x10002eca4
void __cdecl -[DLWWireguardSocket doReadData:](DLWWireguardSocket *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x19
  char *readBuffer; // x21
  void *v7; // x22
  char *v8; // x23
  DLWAmneziaWGObfuscator *awg; // x0
  DLWLogger *v10; // x21
  NSString *v11; // x0
  NSString *v12; // x20
  size_t v13; // x24
  const __CFString *v14; // x3
  signed __int64 v15; // x0
  void *v16; // x25
  NSString *v17; // x0
  char v18; // w25
  const void *v19; // x0
  int v20; // w24
  unsigned __int64 v21; // x1
  unsigned __int64 v22; // x23
  DLWAmneziaWGObfuscator *v23; // x0
  DLWLogger *v24; // x21
  NSString *v25; // x22
  DLWLogger *v26; // x22
  NSString *v27; // x24
  DLWDispatchTimer *v28; // x21
  DLWWireguardSocket *v29; // x0
  char *v30; // x2
  unsigned __int64 v31; // x3
  __int64 v32; // x4
  NSString *v33; // [xsp+0h] [xbp-70h]
  void *v34; // [xsp+8h] [xbp-68h]
  __int64 v35; // [xsp+10h] [xbp-60h]
  size_t __n; // [xsp+18h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  if ( !self->tunnel )
    goto LABEL_75;
  readBuffer = self->readBuffer;
  if ( !readBuffer )
    goto LABEL_75;
  v7 = objc_msgSend(v4, "length");
  __n = (size_t)v7;
  v8 = (char *)objc_msgSend(objc_retainAutorelease(v5), "bytes");
  awg = self->awg;
  if ( !awg )
  {
    v13 = (size_t)v7;
    if ( self->wgobfs )
    {
      if ( (unsigned __int64)objc_msgSend(v5, "length") >= 0x821 )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          v33 = v12;
          v34 = objc_msgSend(v5, "length");
          goto LABEL_12;
        }
        goto LABEL_75;
      }
      memcpy(readBuffer, objc_msgSend(objc_retainAutorelease(v5), "bytes"), (size_t)objc_msgSend(v5, "length"));
      if ( !(unsigned int)wgobfs_deobfs_payload((int)readBuffer, (int)&__n, (int)self + 186) )
      {
        if ( byte_100804E10 != 1 )
          goto LABEL_75;
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v10,
          "log:format:",
          1,
          CFSTR("wireguard <%@> drop invalid wgobfs packet, length => %ld"),
          v12,
          objc_msgSend(v5, "length"),
          v35);
        goto LABEL_28;
      }
      v13 = __n;
      v8 = readBuffer;
      if ( __n >= 0x801 )
      {
        if ( byte_100804E10 != 1 )
          goto LABEL_75;
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        v12 = v17;
        v34 = (void *)__n;
        goto LABEL_26;
      }
    }
    if ( v13 >= 5 && self->reserved )
    {
      if ( v8 != readBuffer )
      {
        if ( v13 >= 0x801 )
        {
          if ( byte_100804E10 != 1 )
            goto LABEL_75;
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          v12 = v11;
          v34 = (void *)__n;
          goto LABEL_7;
        }
        v19 = objc_msgSend(objc_retainAutorelease(v5), "bytes");
        memcpy(readBuffer, v19, __n);
        v8 = readBuffer;
      }
      readBuffer[3] = 0;
      *(_WORD *)(readBuffer + 1) = 0;
      v18 = 1;
      LODWORD(v13) = __n;
    }
    else
    {
      v18 = 1;
    }
LABEL_40:
    v20 = wireguard_read((__int64)self->tunnel, (__int64)v8, v13, (unsigned __int8 *)readBuffer);
    v22 = v21;
    v23 = self->awg;
    if ( v23 && (v18 & 1) == 0 )
    {
      if ( v20 <= 1 )
      {
        if ( v20 )
        {
          if ( v20 != 1 )
            goto LABEL_74;
          goto LABEL_61;
        }
      }
      else
      {
        if ( v20 == 2 )
        {
LABEL_54:
          if ( byte_100804E10 == 1 )
          {
            v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v25 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v24,
              "log:format:",
              1,
              CFSTR("wireguard <%@> drop invalid network packet => %s"),
              v25,
              wireguard_strerror(v22));
LABEL_70:
            objc_release(v25);
            objc_release(v24);
            goto LABEL_74;
          }
          goto LABEL_74;
        }
        if ( v20 != 6 && v20 != 4 )
          goto LABEL_74;
      }
      -[DLWAmneziaWGObfuscator updateUDPWindowWithAuthenticatedPacketSize:](
        v23,
        "updateUDPWindowWithAuthenticatedPacketSize:",
        v7);
    }
    if ( v20 > 3 )
    {
      if ( v20 == 6 )
      {
        if ( v22 >= 0x801 )
        {
          if ( byte_100804E10 == 1 )
          {
            v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v25 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v24,
              "log:format:",
              0,
              CFSTR("wireguard <%@> invalid ipv6 packet size => %ld"),
              v25,
              v22);
            goto LABEL_70;
          }
          goto LABEL_74;
        }
        v29 = self;
        v30 = readBuffer;
        v31 = v22;
        v32 = 1;
      }
      else
      {
        if ( v20 != 4 )
          goto LABEL_74;
        if ( v22 >= 0x801 )
        {
          if ( byte_100804E10 == 1 )
          {
            v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v25 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v24,
              "log:format:",
              0,
              CFSTR("wireguard <%@> invalid ipv4 packet size => %ld"),
              v25,
              v22);
            goto LABEL_70;
          }
LABEL_74:
          -[DLWWireguardSocket scheduleNextTickPacket](self, "scheduleNextTickPacket");
          goto LABEL_75;
        }
        v29 = self;
        v30 = readBuffer;
        v31 = v22;
        v32 = 0;
      }
      -[DLWLowSocket handleIncomingIPPacketWithBytes:length:isIPv6:](
        v29,
        "handleIncomingIPPacketWithBytes:length:isIPv6:",
        v30,
        v31,
        v32);
      goto LABEL_74;
    }
    if ( v20 != 1 )
    {
      if ( v20 != 2 )
        goto LABEL_74;
      goto LABEL_54;
    }
LABEL_61:
    if ( byte_100804E10 == 1 )
    {
      v26 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v27 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
      -[DLWLogger log:format:](v26, "log:format:", 3, CFSTR("wireguard <%@> write to network => %ld"), v27, v22);
      objc_release(v27);
      objc_release(v26);
    }
    if ( v22 )
      -[DLWWireguardSocket sendSocketBuffer:length:](self, "sendSocketBuffer:length:", readBuffer, v22);
    self->flags |= 1u;
    -[DLWWireguardSocket setHandshakes:](self, "setHandshakes:", 0);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWWireguardSocket handshakeTimer](self, "handshakeTimer"));
    -[DLWDispatchTimer stop](v28, "stop");
    objc_release(v28);
    -[DLWWireguardSocket setHandshakeTimer:](self, "setHandshakeTimer:", 0);
    -[DLWLowSocket sendPendingPackets](self, "sendPendingPackets");
    goto LABEL_74;
  }
  if ( (unsigned __int64)v7 < 0x801 )
  {
    v15 = -[DLWAmneziaWGObfuscator deobfsBuffer:src:length:](awg, "deobfsBuffer:src:length:", readBuffer, v8, v7);
    v16 = (void *)v15;
    if ( v15 < 1 )
    {
      v13 = (size_t)v7;
      if ( v15 < 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v10,
            "log:format:",
            0,
            CFSTR("wireguard <%@> received message with unknown type code => %d length => %ld"),
            v12,
            v16,
            v7);
LABEL_28:
          objc_release(v12);
          objc_release(v10);
          goto LABEL_75;
        }
        goto LABEL_75;
      }
    }
    else
    {
      if ( (unsigned __int64)v15 >= 0x801 )
      {
        if ( byte_100804E10 != 1 )
          goto LABEL_75;
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
        v12 = v17;
        v34 = v16;
LABEL_26:
        v33 = v17;
        v14 = CFSTR("wireguard <%@> deobfs output oversized => %ld");
        goto LABEL_27;
      }
      __n = v15;
      v13 = v15;
      v8 = readBuffer;
    }
    v18 = !-[DLWAmneziaWGObfuscator isTransportPacket:length:](self->awg, "isTransportPacket:length:", v8, v13);
    goto LABEL_40;
  }
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    v12 = v11;
    v34 = v7;
LABEL_7:
    v33 = v11;
LABEL_12:
    v14 = CFSTR("wireguard <%@> received oversized packet => %ld");
LABEL_27:
    -[DLWLogger log:format:](v10, "log:format:", 0, v14, v33, v34, v35);
    goto LABEL_28;
  }
LABEL_75:
  objc_release(v5);
}
