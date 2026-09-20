// -[DLWTailscaleSocket setupUDPSocket] @ 0x10012fbb0
bool __cdecl -[DLWTailscaleSocket setupUDPSocket](DLWTailscaleSocket *self, SEL a2)
{
  bool v2; // w21
  int v4; // w0
  unsigned int v5; // w19
  int *v6; // x0
  int v7; // w22
  DLWLogger *v8; // x21
  DLWLogger *v9; // x20
  int *v10; // x0
  DLWLogger *v11; // x21
  OS_dispatch_queue *v12; // x21
  dispatch_source_t v13; // x22
  void *v14; // x24
  DLWLogger *v15; // x19
  int *v16; // x0
  _QWORD v18[4]; // [xsp+18h] [xbp-108h] BYREF
  id v19[2]; // [xsp+38h] [xbp-E8h] BYREF
  unsigned int v20; // [xsp+48h] [xbp-D8h]
  _QWORD handler[4]; // [xsp+50h] [xbp-D0h] BYREF
  id v22[2]; // [xsp+70h] [xbp-B0h] BYREF
  unsigned int v23; // [xsp+80h] [xbp-A0h]
  id location; // [xsp+88h] [xbp-98h] BYREF
  socklen_t v25; // [xsp+94h] [xbp-8Ch] BYREF
  sockaddr v26; // [xsp+98h] [xbp-88h] BYREF
  sockaddr v27; // [xsp+A8h] [xbp-78h] BYREF

  if ( (self->_udp4Sock & 0x80000000) == 0 )
    return 1;
  v4 = socket(2, 2, 0);
  if ( v4 < 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v16 = __error();
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        0,
        CFSTR("tailscale: failed to create UDP socket: %s"),
        strerror(*v16));
      objc_release(v15);
    }
    return 0;
  }
  v5 = v4;
  sub_10012FFB0();
  *(_QWORD *)&v27.sa_len = 2845966864LL;
  *(_QWORD *)&v27.sa_data[6] = 0;
  if ( bind(v5, &v27, 0x10u) )
  {
    v6 = __error();
    if ( byte_100804E10 == 1 )
    {
      v7 = *v6;
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        1,
        CFSTR("tailscale: failed to bind UDP socket to 0.0.0.0:%u: %s; falling back to ephemeral port"),
        41641,
        strerror(v7));
      objc_release(v8);
    }
    *(_WORD *)v27.sa_data = 0;
    if ( bind(v5, &v27, 0x10u) )
    {
      if ( byte_100804E10 == 1 )
      {
        v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v10 = __error();
        -[DLWLogger log:format:](
          v9,
          "log:format:",
          0,
          CFSTR("tailscale: failed to bind UDP socket: %s"),
          strerror(*v10));
        objc_release(v9);
      }
      close(v5);
      return 0;
    }
  }
  v25 = 16;
  if ( !getsockname(v5, &v26, &v25) && byte_100804E10 == 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](
      v11,
      "log:format:",
      2,
      CFSTR("tailscale: UDP socket bound to 0.0.0.0:%u"),
      bswap32(*(unsigned __int16 *)v26.sa_data) >> 16);
    objc_release(v11);
  }
  objc_initWeak(&location, self);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v13 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, v5, 0, (dispatch_queue_t)v12);
  objc_release(v12);
  v2 = v13 != 0;
  if ( v13 )
  {
    self->_udp4Sock = v5;
    objc_storeStrong((id *)&self->_udp4ReadSource, v13);
    v14 = (void *)(self->_udp4SocketGeneration + 1);
    self->_udp4SocketGeneration = (unsigned __int64)v14;
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_1001300F8;
    handler[3] = &unk_10071BF40;
    objc_copyWeak(v22, &location);
    v22[1] = v14;
    v23 = v5;
    dispatch_source_set_event_handler(v13, handler);
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_100130334;
    v18[3] = &unk_10071BF40;
    objc_copyWeak(v19, &location);
    v20 = v5;
    v19[1] = v14;
    dispatch_source_set_cancel_handler(v13, v18);
    dispatch_resume(v13);
    tailscale_client_reset_udp4_availability(self->_tc);
    -[DLWTailscaleSocket refreshLocalEndpoints](self, "refreshLocalEndpoints");
    objc_destroyWeak(v19);
    objc_destroyWeak(v22);
  }
  else
  {
    close(v5);
  }
  objc_release(v13);
  objc_destroyWeak(&location);
  return v2;
}
