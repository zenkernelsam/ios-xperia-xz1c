// -[DLWUdpSocket setupSocketWithAddress:] @ 0x10002014c
void __cdecl -[DLWUdpSocket setupSocketWithAddress:](DLWUdpSocket *self, SEL a2, id a3)
{
  NSData *v4; // x0
  NSData *v5; // x19
  int v6; // w0
  id WeakRetained; // x0
  void *v8; // x21
  NSData *v9; // x22
  OS_dispatch_queue *v10; // x23
  NSData *v11; // x22
  unsigned int v12; // w22
  id v13; // x20
  DLWLogger *v14; // x22
  id v15; // [xsp+18h] [xbp-78h] BYREF
  unsigned __int16 v16; // [xsp+26h] [xbp-6Ah] BYREF
  _QWORD block[4]; // [xsp+28h] [xbp-68h] BYREF
  id v18; // [xsp+48h] [xbp-48h]
  DLWUdpSocket *v19; // [xsp+50h] [xbp-40h]
  id v20; // [xsp+58h] [xbp-38h]

  v4 = (NSData *)objc_retain(a3);
  if ( v4 )
  {
    v5 = v4;
    -[DLWUdpSocket setAddress:](self, "setAddress:", v4);
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket address](self, "address"));
  }
  -[DLWUdpSocket setConnected:](self, "setConnected:", 0);
  self->flags &= ~4u;
  -[DLWUdpSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWUdpSocket unsetReadWriteEvent](self, "unsetReadWriteEvent");
  v6 = (unsigned int)objc_msgSend(
                       (id)objc_opt_class(self),
                       "createSocketWithAddress:toInterface:",
                       v5,
                       self->interfaceIndex);
  self->socketFD = v6;
  if ( v6 == -1 )
  {
    -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", CFSTR("connect error"));
  }
  else
  {
    -[DLWUdpSocket setConnected:](self, "setConnected:", 1);
    -[DLWUdpSocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
    -[DLWUdpSocket setupReadWriteEvent](self, "setupReadWriteEvent");
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    v8 = WeakRetained;
    if ( WeakRetained && (objc_opt_respondsToSelector(WeakRetained, "udpSocket:didConnectToAddress:") & 1) != 0 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket address](self, "address"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100020388;
      block[3] = &unk_100718890;
      v18 = objc_retain(v8);
      v19 = self;
      v20 = v9;
      v11 = objc_retain(v9);
      dispatch_async((dispatch_queue_t)v10, block);
      objc_release(v10);
      objc_release(v20);
      objc_release(v18);
      objc_release(v11);
    }
    -[DLWUdpSocket resumeWriteSource](self, "resumeWriteSource");
    v15 = 0;
    v12 = -[DLWUdpSocket getLocalHost:port:](self, "getLocalHost:port:", &v15, &v16);
    v13 = objc_retain(v15);
    if ( v12 && byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("udp socket local host => %@:%hu"), v13, v16);
      objc_release(v14);
    }
    objc_release(v13);
    objc_release(v8);
  }
  objc_release(v5);
}
