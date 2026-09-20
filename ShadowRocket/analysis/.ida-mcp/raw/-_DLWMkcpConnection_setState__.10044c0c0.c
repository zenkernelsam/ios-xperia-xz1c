// -[DLWMkcpConnection setState:] @ 0x10044c0c0
void __cdecl -[DLWMkcpConnection setState:](DLWMkcpConnection *self, SEL a2, unsigned __int8 a3)
{
  int v3; // w20
  DLWMkcpReceivingWorker *v5; // x20
  DLWMkcpSendingWorker *v6; // x20
  NSDictionary *v7; // x20
  NSError *v8; // x21
  DLWMkcpReceivingWorker *v9; // x20
  DLWMkcpSendingWorker *v10; // x19
  DLWMkcpReceivingWorker *v11; // x19
  NSErrorUserInfoKey v12; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v13; // [xsp+10h] [xbp-30h] BYREF

  v3 = a3;
  self->_state = a3;
  -[DLWMkcpConnection setStateBeginTime:](self, "setStateBeginTime:", -[DLWMkcpConnection elapsed](self, "elapsed"));
  if ( v3 > 2 )
  {
    if ( v3 == 3 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
      -[DLWMkcpReceivingWorker closeRead](v9, "closeRead");
      objc_release(v9);
    }
    else if ( v3 != 4 )
    {
      if ( v3 == 5 )
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
        -[DLWMkcpReceivingWorker closeRead](v5, "closeRead");
        objc_release(v5);
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
        -[DLWMkcpSendingWorker closeWrite](v6, "closeWrite");
        objc_release(v6);
        v12 = NSLocalizedDescriptionKey;
        v13 = CFSTR("mkcp state terminated");
        v7 = objc_retainAutoreleasedReturnValue(
               +[NSDictionary dictionaryWithObjects:forKeys:count:](
                 &OBJC_CLASS___NSDictionary,
                 "dictionaryWithObjects:forKeys:count:",
                 &v13,
                 &v12,
                 1));
        v8 = objc_retainAutoreleasedReturnValue(
               +[NSError errorWithDomain:code:userInfo:](
                 &OBJC_CLASS___NSError,
                 "errorWithDomain:code:userInfo:",
                 CFSTR("DLWMkcpErrorDomain"),
                 -3,
                 v7));
        -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v8);
        objc_release(v8);
        objc_release(v7);
      }
      return;
    }
LABEL_10:
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
    -[DLWMkcpSendingWorker closeWrite](v10, "closeWrite");
    objc_release(v10);
    return;
  }
  if ( v3 != 1 )
  {
    if ( v3 != 2 )
      return;
    goto LABEL_10;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
  -[DLWMkcpReceivingWorker closeRead](v11, "closeRead");
  objc_release(v11);
}
