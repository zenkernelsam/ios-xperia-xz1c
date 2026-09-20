// -[DLWMkcpSendingWorker initWithConnection:] @ 0x1004523d4
DLWMkcpSendingWorker *__cdecl -[DLWMkcpSendingWorker initWithConnection:](DLWMkcpSendingWorker *self, SEL a2, id a3)
{
  id v4; // x19
  DLWMkcpSendingWorker *v5; // x0
  DLWMkcpSendingWorker *v6; // x20
  void *v7; // x21
  void *v8; // x21
  DLWMkcpSendingWindow *v9; // x21
  DLWMkcpSendingWorker *v10; // x22
  DLWMkcpSendingWindow *v11; // x21
  _QWORD v13[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  objc_super v15; // [xsp+30h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v15.receiver = self;
  v15.super_class = (Class)&OBJC_CLASS___DLWMkcpSendingWorker;
  v5 = -[DLWMkcpSendingWorker init](&v15, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWMkcpSendingWorker setConn:](v5, "setConn:", v4);
    -[DLWMkcpSendingWorker setFastResend:](v6, "setFastResend:", 2);
    -[DLWMkcpSendingWorker setRemoteNextNumber:](v6, "setRemoteNextNumber:", 32);
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "config"));
    -[DLWMkcpSendingWorker setControlWindow:](v6, "setControlWindow:", objc_msgSend(v7, "sendingInFlightSize"));
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "config"));
    -[DLWMkcpSendingWorker setWindowSize:](v6, "setWindowSize:", objc_msgSend(v8, "sendingBufferSize"));
    objc_release(v8);
    v9 = objc_alloc(&OBJC_CLASS___DLWMkcpSendingWindow);
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_100452534;
    v13[3] = &unk_1007327D8;
    v10 = objc_retain(v6);
    v14 = v10;
    v11 = -[DLWMkcpSendingWindow initWithWithWorker:onPacketLoss:](v9, "initWithWithWorker:onPacketLoss:", v10, v13);
    -[DLWMkcpSendingWorker setWindow:](v10, "setWindow:", v11);
    objc_release(v11);
    objc_release(v14);
  }
  objc_release(v4);
  return v6;
}
