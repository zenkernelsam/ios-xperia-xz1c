// -[DLWUdpSocket doReceive] @ 0x10001feb4
void __cdecl -[DLWUdpSocket doReceive](DLWUdpSocket *self, SEL a2)
{
  char *v3; // x21
  ssize_t v4; // x0
  ssize_t v5; // x22
  char *v6; // x2
  id WeakRetained; // x20
  NSData *v8; // x21
  OS_dispatch_queue *v9; // x22
  NSData *v10; // x21
  int *v11; // x0
  NSString *v12; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  DLWUdpSocket *v15; // [xsp+30h] [xbp-30h]
  id v16; // [xsp+38h] [xbp-28h]

  -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](
    self->readBuffer,
    "ensureCapacityForWrite:",
    -[DLWUdpSocket bytesAvailable](self, "bytesAvailable"));
  v3 = -[GCDAsyncSocketPreBuffer writeBuffer](self->readBuffer, "writeBuffer");
  v4 = recv(self->socketFD, v3, -[DLWUdpSocket bytesAvailable](self, "bytesAvailable"), 0);
  v5 = v4;
  if ( v4 < 1 )
  {
    if ( v4 && *__error() != 35 )
    {
      -[DLWUdpSocket setBytesAvailable:](self, "setBytesAvailable:", 0);
      v11 = __error();
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("recv error => %s"),
                strerror(*v11)));
      -[DLWUdpSocket closeWithReason:](self, "closeWithReason:", v12);
      objc_release(v12);
    }
    else
    {
      -[DLWUdpSocket setBytesAvailable:](self, "setBytesAvailable:", 0);
      -[DLWUdpSocket resumeReadSource](self, "resumeReadSource");
    }
  }
  else
  {
    if ( -[DLWUdpSocket bytesAvailable](self, "bytesAvailable") <= v4 )
      v6 = 0;
    else
      v6 = (char *)-[DLWUdpSocket bytesAvailable](self, "bytesAvailable") - v5;
    -[DLWUdpSocket setBytesAvailable:](self, "setBytesAvailable:", v6);
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    if ( WeakRetained )
    {
      -[DLWUdpSocket setRxPackets:](self, "setRxPackets:", (char *)-[DLWUdpSocket rxPackets](self, "rxPackets") + 1);
      v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v3, v5));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000200E8;
      block[3] = &unk_100718890;
      v14 = objc_retain(WeakRetained);
      v15 = self;
      v16 = v8;
      v10 = objc_retain(v8);
      dispatch_async((dispatch_queue_t)v9, block);
      objc_release(v9);
      objc_release(v16);
      objc_release(v14);
      objc_release(v10);
    }
    if ( -[DLWUdpSocket bytesAvailable](self, "bytesAvailable") )
      -[DLWUdpSocket doReceive](self, "doReceive");
    else
      -[DLWUdpSocket resumeReadSource](self, "resumeReadSource");
    objc_release(WeakRetained);
  }
}
