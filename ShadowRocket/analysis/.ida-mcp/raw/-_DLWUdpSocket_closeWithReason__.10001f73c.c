// -[DLWUdpSocket closeWithReason:] @ 0x10001f73c
void __cdecl -[DLWUdpSocket closeWithReason:](DLWUdpSocket *self, SEL a2, id a3)
{
  __CFString *v4; // x19
  unsigned int flags; // w8
  DLWLogger *v6; // x21
  NSString *v7; // x0
  NSString *v8; // x22
  const __CFString *v9; // x23
  __int64 v10; // x0
  const __CFString *v11; // x8
  OS_dispatch_source *v12; // x21
  OS_dispatch_source *v13; // x21
  id WeakRetained; // x21
  DLWUdpSocket *v15; // x0
  DLWUdpSocket *v16; // x22
  OS_dispatch_queue *v17; // x23
  _QWORD block[4]; // [xsp+20h] [xbp-60h] BYREF
  id v19; // [xsp+40h] [xbp-40h]
  id v20; // [xsp+48h] [xbp-38h]

  v4 = (__CFString *)objc_retain(a3);
  flags = self->flags;
  if ( (flags & 4) == 0 )
  {
    self->flags = flags | 4;
    -[DLWUdpSocket setConnected:](self, "setConnected:", 0);
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket host](self, "host"));
      v8 = v7;
      if ( v7 )
        v9 = (const __CFString *)v7;
      else
        v9 = CFSTR("<unknown>");
      v10 = -[DLWUdpSocket port](self, "port");
      v11 = CFSTR("dealloc");
      if ( v4 )
        v11 = v4;
      -[DLWLogger log:format:](v6, "log:format:", 3, CFSTR("udp socket close => %@:%hu reason => %@"), v9, v10, v11);
      objc_release(v8);
      objc_release(v6);
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
    objc_release(v12);
    if ( v12 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
      dispatch_source_cancel((dispatch_source_t)v13);
      objc_release(v13);
      -[DLWUdpSocket setTimer:](self, "setTimer:", 0);
    }
    -[DLWUdpSocket unsetReadWriteEvent](self, "unsetReadWriteEvent");
    if ( (self->flags & 0x10) != 0 )
    {
      objc_storeWeak((id *)&self->delegate, 0);
    }
    else
    {
      WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
      if ( WeakRetained )
      {
        if ( (self->flags & 0x40) != 0 )
          v15 = 0;
        else
          v15 = self;
        v16 = objc_retain(v15);
        if ( (objc_opt_respondsToSelector(WeakRetained, "udpSocketDidClose:") & 1) != 0 )
        {
          v17 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_10001F974;
          block[3] = &unk_1007186A0;
          v19 = objc_retain(WeakRetained);
          v20 = objc_retain(v16);
          dispatch_async((dispatch_queue_t)v17, block);
          objc_release(v17);
          objc_release(v20);
          objc_release(v19);
        }
        if ( (self->flags & 8) != 0 )
          objc_storeWeak((id *)&self->delegate, 0);
        objc_release(v16);
      }
      objc_release(WeakRetained);
    }
  }
  objc_release(v4);
}
