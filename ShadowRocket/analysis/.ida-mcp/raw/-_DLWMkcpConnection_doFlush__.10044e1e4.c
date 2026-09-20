// -[DLWMkcpConnection doFlush:] @ 0x10044e1e4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpConnection doFlush:](DLWMkcpConnection *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x20
  NSDictionary *v5; // x21
  NSError *v6; // x22
  DLWMkcpSendingWorker *v7; // x21
  unsigned int v8; // w22
  DLWMkcpReceivingWorker *v9; // x21
  DLWMkcpSendingWorker *v10; // x21
  NSErrorUserInfoKey v11; // [xsp+8h] [xbp-38h] BYREF
  const __CFString *v12; // [xsp+10h] [xbp-30h] BYREF

  v3 = *(_QWORD *)&a3;
  if ( -[DLWMkcpConnection state](self, "state") != 5 )
  {
    if ( !-[DLWMkcpConnection state](self, "state")
      && ((unsigned int)v3 - -[DLWMkcpConnection lastIncomingTime](self, "lastIncomingTime")) >> 4 >= 0x753 )
    {
      v11 = NSLocalizedDescriptionKey;
      v12 = CFSTR("mkcp lastIncomingTime");
      v5 = objc_retainAutoreleasedReturnValue(
             +[NSDictionary dictionaryWithObjects:forKeys:count:](
               &OBJC_CLASS___NSDictionary,
               "dictionaryWithObjects:forKeys:count:",
               &v12,
               &v11,
               1));
      v6 = objc_retainAutoreleasedReturnValue(
             +[NSError errorWithDomain:code:userInfo:](
               &OBJC_CLASS___NSError,
               "errorWithDomain:code:userInfo:",
               CFSTR("DLWMkcpErrorDomain"),
               -3,
               v5));
      -[DLWMkcpConnection closeWithError:](self, "closeWithError:", v6);
      objc_release(v6);
      objc_release(v5);
    }
    if ( -[DLWMkcpConnection state](self, "state") == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection sendingWorker](self, "sendingWorker"));
      v8 = -[DLWMkcpSendingWorker isEmpty](v7, "isEmpty");
      objc_release(v7);
      if ( v8 )
        -[DLWMkcpConnection setState:](self, "setState:", 3);
    }
    if ( -[DLWMkcpConnection state](self, "state") == 3 )
    {
      -[DLWMkcpConnection ping:command:](self, "ping:command:", v3, 2);
      if ( (unsigned int)v3 - -[DLWMkcpConnection stateBeginTime](self, "stateBeginTime") >= 0x1F41 )
        -[DLWMkcpConnection setState:](self, "setState:", 5);
    }
    else
    {
      if ( -[DLWMkcpConnection state](self, "state") == 4
        && (unsigned int)v3 - -[DLWMkcpConnection stateBeginTime](self, "stateBeginTime") >= 0xFA1 )
      {
        -[DLWMkcpConnection setState:](self, "setState:", 3);
      }
      if ( -[DLWMkcpConnection state](self, "state") == 1
        && (unsigned int)v3 - -[DLWMkcpConnection stateBeginTime](self, "stateBeginTime") >= 0x3A99 )
      {
        -[DLWMkcpConnection setState:](self, "setState:", 3);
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
  }
}
