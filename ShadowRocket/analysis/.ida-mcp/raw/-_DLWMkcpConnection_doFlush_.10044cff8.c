// -[DLWMkcpConnection doFlush] @ 0x10044cff8
void __cdecl -[DLWMkcpConnection doFlush](DLWMkcpConnection *self, SEL a2)
{
  __int64 v3; // x20
  NSDictionary *v4; // x20
  NSError *v5; // x21
  DLWMkcpSendingWorker *v6; // x21
  DLWMkcpReceivingWorker *v7; // x22
  unsigned int v8; // w23
  DLWMkcpReceivingWorker *v9; // x21
  DLWMkcpSendingWorker *v10; // x21
  NSErrorUserInfoKey v11; // [xsp+8h] [xbp-48h] BYREF
  const __CFString *v12; // [xsp+10h] [xbp-40h] BYREF

  v3 = -[DLWMkcpConnection elapsed](self, "elapsed");
  if ( (unsigned int)v3 - -[DLWMkcpConnection lastIncomingTime](self, "lastIncomingTime") > 0x2710
    || -[DLWMkcpConnection isTerminating](self, "isTerminating") )
  {
    -[DLWMkcpConnection ping:command:](self, "ping:command:", v3, 2);
    v11 = NSLocalizedDescriptionKey;
    v12 = CFSTR("mkcp last incoming time");
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSDictionary dictionaryWithObjects:forKeys:count:](
             &OBJC_CLASS___NSDictionary,
             "dictionaryWithObjects:forKeys:count:",
             &v12,
             &v11,
             1));
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSError errorWithDomain:code:userInfo:](
             &OBJC_CLASS___NSError,
             "errorWithDomain:code:userInfo:",
             CFSTR("DLWMkcpErrorDomain"),
             -2,
             v4));
    -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v5);
    objc_release(v5);
    objc_release(v4);
    return;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
  if ( -[DLWMkcpSendingWorker updateNecessary](v6, "updateNecessary") )
  {
    objc_release(v6);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
    v8 = -[DLWMkcpReceivingWorker updateNecessary](v7, "updateNecessary");
    objc_release(v7);
    objc_release(v6);
    if ( !v8 )
      return;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection receivingWorker](self, "receivingWorker"));
  -[DLWMkcpReceivingWorker flush:](v9, "flush:", v3);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
  -[DLWMkcpSendingWorker flush:](v10, "flush:", v3);
  objc_release(v10);
  if ( (unsigned int)v3 - -[DLWMkcpConnection lastPingTime](self, "lastPingTime") >= 0xBB8 )
    -[DLWMkcpConnection ping:command:](self, "ping:command:", v3, 3);
}
