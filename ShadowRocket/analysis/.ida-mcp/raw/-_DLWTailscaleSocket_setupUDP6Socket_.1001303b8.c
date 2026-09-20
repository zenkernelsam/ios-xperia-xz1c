// -[DLWTailscaleSocket setupUDP6Socket] @ 0x1001303b8
bool __cdecl -[DLWTailscaleSocket setupUDP6Socket](DLWTailscaleSocket *self, SEL a2)
{
  bool v2; // w21
  int v4; // w0
  unsigned int v5; // w19
  DLWLogger *v6; // x21
  int *v7; // x0
  int *v8; // x0
  int v9; // w21
  DLWLogger *v10; // x22
  DLWLogger *v11; // x20
  int *v12; // x0
  DLWLogger *v13; // x21
  OS_dispatch_queue *v14; // x21
  dispatch_source_t v15; // x22
  void *v16; // x25
  DLWLogger *v17; // x19
  int *v18; // x0
  _QWORD v20[4]; // [xsp+18h] [xbp-118h] BYREF
  id v21[2]; // [xsp+38h] [xbp-F8h] BYREF
  unsigned int v22; // [xsp+48h] [xbp-E8h]
  _QWORD handler[4]; // [xsp+50h] [xbp-E0h] BYREF
  id v24[2]; // [xsp+70h] [xbp-C0h] BYREF
  unsigned int v25; // [xsp+80h] [xbp-B0h]
  id location; // [xsp+88h] [xbp-A8h] BYREF
  socklen_t v27; // [xsp+90h] [xbp-A0h] BYREF
  sockaddr v28; // [xsp+94h] [xbp-9Ch] BYREF
  _BYTE v29[28]; // [xsp+B0h] [xbp-80h] BYREF
  int v30; // [xsp+CCh] [xbp-64h] BYREF

  if ( (self->_udp6Sock & 0x80000000) == 0 )
    return 1;
  v4 = socket(30, 2, 0);
  if ( v4 < 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = __error();
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        0,
        CFSTR("tailscale: failed to create UDP6 socket: %s"),
        strerror(*v18));
      objc_release(v17);
    }
    return 0;
  }
  v5 = v4;
  sub_10012FFB0();
  v30 = 1;
  if ( setsockopt(v5, 41, 27, &v30, 4u) && byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v7 = __error();
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      1,
      CFSTR("tailscale: failed to set UDP6 IPV6_V6ONLY: %s"),
      strerror(*v7));
    objc_release(v6);
  }
  memset(&v29[4], 0, 24);
  *(_DWORD *)v29 = -1448993252;
  *(in6_addr *)&v29[8] = in6addr_any;
  if ( bind(v5, (const sockaddr *)v29, 0x1Cu) )
  {
    v8 = __error();
    if ( byte_100804E10 == 1 )
    {
      v9 = *v8;
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        1,
        CFSTR("tailscale: failed to bind UDP6 socket to [::]:%u: %s; falling back to ephemeral port"),
        41641,
        strerror(v9));
      objc_release(v10);
    }
    *(_WORD *)&v29[2] = 0;
    if ( bind(v5, (const sockaddr *)v29, 0x1Cu) )
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = __error();
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          0,
          CFSTR("tailscale: failed to bind UDP6 socket: %s"),
          strerror(*v12));
        objc_release(v11);
      }
      close(v5);
      return 0;
    }
  }
  v27 = 28;
  if ( !getsockname(v5, &v28, &v27) && byte_100804E10 == 1 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v13,
      "log:format:",
      2,
      CFSTR("tailscale: UDP6 socket bound to [::]:%u"),
      bswap32(*(unsigned __int16 *)v28.sa_data) >> 16);
    objc_release(v13);
  }
  objc_initWeak(&location, self);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v15 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, v5, 0, (dispatch_queue_t)v14);
  objc_release(v14);
  v2 = v15 != 0;
  if ( v15 )
  {
    self->_udp6Sock = v5;
    objc_storeStrong((id *)&self->_udp6ReadSource, v15);
    v16 = (void *)(self->_udp6SocketGeneration + 1);
    self->_udp6SocketGeneration = (unsigned __int64)v16;
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_100130810;
    handler[3] = &unk_10071BF40;
    objc_copyWeak(v24, &location);
    v24[1] = v16;
    v25 = v5;
    dispatch_source_set_event_handler(v15, handler);
    v20[0] = _NSConcreteStackBlock;
    v20[1] = 3254779904LL;
    v20[2] = sub_100130A58;
    v20[3] = &unk_10071BF40;
    objc_copyWeak(v21, &location);
    v22 = v5;
    v21[1] = v16;
    dispatch_source_set_cancel_handler(v15, v20);
    dispatch_resume(v15);
    tailscale_client_reset_udp6_availability(self->_tc);
    -[DLWTailscaleSocket refreshLocalEndpoints](self, "refreshLocalEndpoints");
    objc_destroyWeak(v21);
    objc_destroyWeak(v24);
  }
  else
  {
    close(v5);
  }
  objc_release(v15);
  objc_destroyWeak(&location);
  return v2;
}
