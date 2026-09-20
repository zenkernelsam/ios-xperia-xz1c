// -[DLWMkcpReceivingWorker initWithConnection:] @ 0x1004501e0
DLWMkcpReceivingWorker *__cdecl -[DLWMkcpReceivingWorker initWithConnection:](
        DLWMkcpReceivingWorker *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWMkcpReceivingWorker *v5; // x0
  DLWMkcpReceivingWorker *v6; // x20
  DLWMkcpReceivingWindow *v7; // x21
  DLWMkcpConnection *v8; // x22
  DLWMkcpReceivingWindow *v9; // x21
  DLWMkcpConnection *v10; // x21
  DLWMkcpConfig *v11; // x22
  DLWMkcpAckList *v12; // x21
  DLWMkcpConnection *v13; // x22
  DLWMkcpAckList *v14; // x21
  objc_super v16; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWMkcpReceivingWorker;
  v5 = -[DLWMkcpReceivingWorker init](&v16, "init");
  v6 = v5;
  if ( v5 )
  {
    -[DLWMkcpReceivingWorker setConn:](v5, "setConn:", v4);
    v7 = objc_alloc(&OBJC_CLASS___DLWMkcpReceivingWindow);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](v6, "conn"));
    v9 = -[DLWMkcpReceivingWindow initWithConnection:](v7, "initWithConnection:", v8);
    -[DLWMkcpReceivingWorker setWindow:](v6, "setWindow:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](v6, "conn"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](v10, "config"));
    -[DLWMkcpReceivingWorker setWindowSize:](
      v6,
      "setWindowSize:",
      -[DLWMkcpConfig receivingInFlightSize](v11, "receivingInFlightSize"));
    objc_release(v11);
    objc_release(v10);
    v12 = objc_alloc(&OBJC_CLASS___DLWMkcpAckList);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWMkcpReceivingWorker conn](v6, "conn"));
    v14 = -[DLWMkcpAckList initWithConnection:](v12, "initWithConnection:", v13);
    -[DLWMkcpReceivingWorker setAckList:](v6, "setAckList:", v14);
    objc_release(v14);
    objc_release(v13);
  }
  objc_release(v4);
  return v6;
}
