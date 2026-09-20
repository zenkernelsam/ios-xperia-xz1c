// -[DLWVmessBackend backendParseData:] @ 0x1000d1650 size=0x778
id __cdecl -[DLWVmessBackend backendParseData:](DLWVmessBackend *self, SEL a2, id a3)
{
  NSData *v4; // x19
  void *v5; // x21
  DLWWSBackend *v6; // x21
  unsigned int v7; // w22
  DLWWSBackend *v8; // x21
  unsigned int v9; // w22
  signed __int64 v10; // x0
  int v11; // w21
  NSData *v12; // x0
  int v13; // w21
  unsigned int v14; // w0
  unsigned __int8 v15; // w0
  int v16; // w21
  DLWLogger *v17; // x21
  const char *v18; // x24
  DLWServer *v19; // x22
  NSString *v20; // x23
  unsigned int v21; // w0
  NSData *v22; // x21
  DLWXUDPPacketParser *v23; // x21
  unsigned __int8 v24; // w22
  NSData *v25; // x20
  NSData *v26; // x0
  unsigned int v27; // w0
  DLWXUDPPacketParser *v28; // x21
  unsigned int v29; // w22
  __int64 v30; // x2
  NSData *v31; // x20
  NSData *v32; // x20
  wa_buf_s *buf; // x0
  wa_buf_s *v34; // x0
  __int128 v36; // [xsp+20h] [xbp-60h] BYREF
  __int128 v37; // [xsp+30h] [xbp-50h]
  __int64 v38; // [xsp+40h] [xbp-40h]

  v4 = (NSData *)objc_retain(a3);
  v38 = 0;
  v36 = 0u;
  v37 = 0u;
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") & 0xFFFFFDFF);
  if ( !-[DLWVmessBackend discardLength](self, "discardLength") )
  {
LABEL_4:
    if ( (-[DLWBackend flags](self, "flags") & 0x10000) != 0 )
    {
      sub_1000C14E4(&v36, (char *)-[NSData length](v4, "length") + self->buf->var2);
      sub_1000C15A0(&v36, self->buf->var4, self->buf->var2);
      sub_1000C15A0(&v36, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
      self->buf->var2 = 0;
    }
    if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
    {
      if ( !(_DWORD)v36 )
        sub_1000C1680(&v36, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
      v7 = -[DLWWSBackend websocketParse:](v6, "websocketParse:", &v36);
      objc_release(v6);
      if ( !v7 )
        goto LABEL_68;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
      v9 = -[DLWWSBackend closed](v8, "closed");
      objc_release(v8);
      if ( v9 )
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x80);
      if ( !(_QWORD)v37 )
        goto LABEL_76;
    }
    if ( (-[DLWBackend flags](self, "flags") & 1) != 0 )
    {
      if ( -[DLWBackend isDatagram](self, "isDatagram") )
      {
        v13 = v36;
        v14 = -[DLWVmessBackend shouldTransformRead](self, "shouldTransformRead");
        if ( !v13 )
        {
          if ( v14 )
          {
            v22 = (NSData *)objc_retainAutoreleasedReturnValue(
                              -[DLWVmessBackend vlessStreamTransformBytes:length:operation:](
                                self,
                                "vlessStreamTransformBytes:length:operation:",
                                -[NSData bytes](objc_retainAutorelease(v4), "bytes"),
                                -[NSData length](v4, "length"),
                                0));
            objc_release(v4);
            v4 = v22;
          }
          v23 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend packetParser](self, "packetParser"));
          v24 = -[DLWXUDPPacketParser parseBuffer:length:](
                  v23,
                  "parseBuffer:length:",
                  -[NSData bytes](objc_retainAutorelease(v4), "bytes"),
                  -[NSData length](v4, "length"));
          objc_release(v23);
          if ( (v24 & 1) != 0 )
            goto LABEL_67;
          goto LABEL_68;
        }
        if ( v14 )
          -[DLWVmessBackend vlessStreamTransformBuffer:operation:](
            self,
            "vlessStreamTransformBuffer:operation:",
            &v36,
            0);
LABEL_65:
        v28 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend packetParser](self, "packetParser"));
        v29 = -[DLWXUDPPacketParser parseBuffer:length:](v28, "parseBuffer:length:", v38, (_QWORD)v37);
        objc_release(v28);
        if ( v29 )
        {
          sub_1000C153C(&v36);
LABEL_67:
          v12 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
          goto LABEL_71;
        }
LABEL_68:
        sub_1000C153C(&v36);
        v30 = -[DLWBackend flags](self, "flags") | 0x100;
LABEL_77:
        -[DLWBackend setFlags:](self, "setFlags:", v30);
        v32 = 0;
        goto LABEL_78;
      }
      v15 = (unsigned __int8)-[DLWBackend flags](self, "flags");
      v16 = v36;
      if ( (v15 & 0x40) != 0 )
      {
        v21 = -[DLWVmessBackend shouldTransformRead](self, "shouldTransformRead");
        if ( !v16 )
        {
          if ( v21 )
          {
            v25 = (NSData *)objc_retainAutoreleasedReturnValue(
                              -[DLWVmessBackend vlessStreamTransformBytes:length:operation:](
                                self,
                                "vlessStreamTransformBytes:length:operation:",
                                -[NSData bytes](objc_retainAutorelease(v4), "bytes"),
                                -[NSData length](v4, "length"),
                                0));
            objc_release(v4);
            v4 = v25;
          }
          v26 = v4;
          goto LABEL_70;
        }
        if ( v21 )
          -[DLWVmessBackend vlessStreamTransformBuffer:operation:](
            self,
            "vlessStreamTransformBuffer:operation:",
            &v36,
            0);
      }
      else
      {
        if ( !(_DWORD)v36 )
          sub_1000C1680(&v36, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
        if ( !(unsigned int)sub_1001D21BC(self->decryptor, &v36) )
        {
          if ( byte_100804E10 == 1 )
          {
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
              v18 = "vless";
            else
              v18 = "vmess";
            v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v20 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v19, "uuid"));
            -[DLWLogger log:format:](
              v17,
              "log:format:",
              3,
              CFSTR("backend %s <%@> decrypt response body fail => %d"),
              v18,
              v20,
              0);
            objc_release(v20);
            objc_release(v19);
            objc_release(v17);
          }
          goto LABEL_68;
        }
      }
LABEL_69:
      v31 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v38,
                (_QWORD)v37,
                1));
      objc_release(v4);
      v26 = v31;
LABEL_70:
      v12 = objc_retain(v26);
      v4 = v12;
      goto LABEL_71;
    }
    if ( (-[DLWBackend flags](self, "flags") & 0x40010) == 0
      || (-[DLWBackend flags](self, "flags") & 8) == 0
      || (-[DLWBackend flags](self, "flags") & 4) != 0 )
    {
LABEL_49:
      if ( !(_DWORD)v36 )
        sub_1000C1680(&v36, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
      if ( -[DLWVmessBackend shouldTransformRead](self, "shouldTransformRead") )
      {
        -[DLWVmessBackend vlessStreamTransformBuffer:operation:](self, "vlessStreamTransformBuffer:operation:", &v36, 0);
        if ( (-[DLWBackend flags](self, "flags") & 0x100) != 0 )
          goto LABEL_68;
        if ( !(_QWORD)v37 )
          goto LABEL_76;
LABEL_61:
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") & 0xFFFEFFFF);
        if ( (-[DLWBackend flags](self, "flags") & 0x20000) != 0 )
        {
          -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") & 0xFFFDFFFF);
          sub_1000C153C(self->buf);
          free(self->buf);
          self->buf = 0;
        }
        if ( !(_QWORD)v37 )
          goto LABEL_76;
        if ( -[DLWBackend isDatagram](self, "isDatagram") )
          goto LABEL_65;
        goto LABEL_69;
      }
      if ( (-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      {
        v27 = sub_1001D3C7C(&v36);
        if ( (v27 & 0x80000000) == 0 )
        {
LABEL_60:
          -[DLWVmessBackend setDiscardLength:](self, "setDiscardLength:", v27);
          goto LABEL_61;
        }
      }
      else
      {
        v27 = sub_1001D2F38(self->decryptor, &v36);
        if ( v27 != -1 )
        {
          if ( (v27 & 0x80000000) != 0 )
            goto LABEL_68;
          goto LABEL_60;
        }
      }
      if ( (_QWORD)v37 )
      {
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x10000);
        buf = self->buf;
        if ( !buf )
        {
          -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x20000);
          v34 = (wa_buf_s *)calloc(1u, 0x28u);
          self->buf = v34;
          sub_1000C14E4(v34, 512);
          buf = self->buf;
        }
        sub_1000C15A0(buf, v38, v37);
      }
      goto LABEL_76;
    }
    if ( !(_DWORD)v36 )
      sub_1000C1680(&v36, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
    v10 = -[DLWBackend httpResponseParse:](self, "httpResponseParse:", &v36);
    if ( v10 == 2 )
    {
      v11 = 256;
    }
    else
    {
      if ( v10 != 1 )
        goto LABEL_48;
      v11 = 4;
    }
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | v11);
LABEL_48:
    if ( !(_QWORD)v37 )
    {
LABEL_76:
      sub_1000C153C(&v36);
      v30 = -[DLWBackend flags](self, "flags") | 0x200;
      goto LABEL_77;
    }
    goto LABEL_49;
  }
  v5 = -[NSData length](v4, "length");
  if ( v5 > (void *)-[DLWVmessBackend discardLength](self, "discardLength") )
  {
    sub_1000C1680(
      &v36,
      (char *)-[DLWVmessBackend discardLength](self, "discardLength")
    + (_QWORD)-[NSData bytes](objc_retainAutorelease(v4), "bytes"),
      (_BYTE *)-[NSData length](v4, "length") - (_BYTE *)-[DLWVmessBackend discardLength](self, "discardLength"));
    -[DLWVmessBackend setDiscardLength:](self, "setDiscardLength:", 0);
    goto LABEL_4;
  }
  -[DLWVmessBackend setDiscardLength:](
    self,
    "setDiscardLength:",
    (_BYTE *)-[DLWVmessBackend discardLength](self, "discardLength") - (_BYTE *)-[NSData length](v4, "length"));
  v12 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
LABEL_71:
  v32 = v12;
LABEL_78:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v32);
}