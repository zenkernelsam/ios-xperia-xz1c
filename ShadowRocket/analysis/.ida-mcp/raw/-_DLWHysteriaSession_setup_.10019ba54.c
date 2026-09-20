// -[DLWHysteriaSession setup] @ 0x10019ba54 size=0x53c
void __cdecl -[DLWHysteriaSession setup](DLWHysteriaSession *self, SEL a2)
{
  DLWServer *v3; // x20
  unsigned int v4; // w21
  DLWLogger *v5; // x20
  NSString *v6; // x21
  DLWServer *v7; // x20
  NSString *v8; // x21
  unsigned int v9; // w22
  id v10; // x20
  _BYTE *v11; // x21
  unsigned __int16 v12; // w8
  DLWServer *v13; // x20
  NSString *v14; // x21
  id v15; // x22
  DLWServer *v16; // x20
  NSString *v17; // x21
  id v18; // x22
  DLWServer *v19; // x20
  NSString *v20; // x21
  unsigned int v21; // w22
  DLWServer *v22; // x0
  DLWServer *v23; // x21
  NSString *v24; // x20
  const __CFString *v25; // x21
  NSString *v26; // x20
  unsigned int v27; // w22
  DLWServer *v28; // x21
  DLWLogger *v29; // x22
  NSString *v30; // x23
  DLWServer *v31; // x20
  NSString *v32; // x21
  unsigned int v33; // w22
  const __CFString *v34; // x20
  DLWLogger *v35; // x21
  NSString *v36; // x22
  OS_dispatch_queue *v37; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = -[DLWServer supportsTFO](v3, "supportsTFO");
  objc_release(v3);
  if ( v4 )
  {
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("hysteria session <%@> send client fast open"), v6);
      objc_release(v6);
      objc_release(v5);
    }
    self->flags |= 0x200u;
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v7, "type"));
  v9 = -[NSString isEqualToString:](v8, "isEqualToString:", CFSTR("Hysteria2"));
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    self->flags = self->flags & 0xFFFFF9FF | 0x400;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession address](self, "address"));
    v11 = objc_msgSend(objc_retainAutorelease(v10), "bytes");
    objc_release(v10);
    if ( v11[1] == 2 )
      v12 = 1252;
    else
      v12 = 1232;
    self->mtu = v12;
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWServer upmbps](v13, "upmbps"));
    v15 = objc_retainAutoreleasedReturnValue(-[NSString hy_conv_bandwidth](v14, "hy_conv_bandwidth"));
    -[DLWHysteriaSession setUpmbps:](self, "setUpmbps:", v15);
    objc_release(v15);
    objc_release(v14);
    objc_release(v13);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServer downmbps](v16, "downmbps"));
    v18 = objc_retainAutoreleasedReturnValue(-[NSString hy_conv_bandwidth](v17, "hy_conv_bandwidth"));
    -[DLWHysteriaSession setDownmbps:](self, "setDownmbps:", v18);
    objc_release(v18);
    objc_release(v17);
    objc_release(v16);
  }
  else
  {
    self->mtu = 1200;
    -[DLWHysteriaSession setUpmbps:](self, "setUpmbps:", CFSTR("auto"));
  }
  v19 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v20 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v19, "obfs"));
  v21 = -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("xplus"));
  objc_release(v20);
  objc_release(v19);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v23 = v22;
  if ( v21 )
  {
    v24 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](v22, "obfsParam"));
    objc_release(v23);
    if ( !-[NSString length](v24, "length") )
      goto LABEL_20;
    self->flags |= 0x10u;
    if ( (byte_100804E10 & 1) == 0 )
      goto LABEL_20;
    v25 = CFSTR("hysteria session <%@> obfs enable");
    goto LABEL_19;
  }
  v26 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v22, "obfs"));
  v27 = -[NSString isEqualToString:](v26, "isEqualToString:", CFSTR("salamander"));
  objc_release(v26);
  objc_release(v23);
  if ( !v27 )
    goto LABEL_21;
  v28 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v24 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](v28, "obfsParam"));
  objc_release(v28);
  if ( -[NSString length](v24, "length") )
  {
    self->flags |= 0x10u;
    self->mtu -= 8;
    if ( byte_100804E10 == 1 )
    {
      v25 = CFSTR("hysteria session <%@> session obfs enable");
LABEL_19:
      v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v29, "log:format:", 3, v25, v30);
      objc_release(v30);
      objc_release(v29);
    }
  }
LABEL_20:
  objc_release(v24);
LABEL_21:
  v31 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v32 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v31, "proto"));
  v33 = -[NSString isEqualToString:](v32, "isEqualToString:", CFSTR("wechat-video"));
  objc_release(v32);
  objc_release(v31);
  if ( v33 )
  {
    self->flags |= 0x40u;
    if ( (byte_100804E10 & 1) != 0 )
    {
      v34 = CFSTR("hysteria session <%@> protocol wechat-video");
LABEL_26:
      v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v36 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](v35, "log:format:", 3, v34, v36);
      objc_release(v36);
      objc_release(v35);
    }
  }
  else if ( byte_100804E10 == 1 )
  {
    v34 = CFSTR("hysteria session <%@> protocol udp");
    goto LABEL_26;
  }
  v37 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10019BF90;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v37, block);
  objc_release(v37);
}