// -[DLWOpenConnectSocket dealloc] @ 0x10011f3c4
void __cdecl -[DLWOpenConnectSocket dealloc](DLWOpenConnectSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  OS_dispatch_queue *v5; // x20
  objc_super v6; // [xsp+8h] [xbp-58h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-48h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("openconnect <%@> dealloc"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  if ( -[DLWOpenConnectSocket sessionState](self, "sessionState") != 6 )
  {
    -[DLWOpenConnectSocket setSessionState:](self, "setSessionState:", 6);
    if ( dispatch_get_specific(self->super.IsOnTargetQueueKey) )
    {
      -[DLWOpenConnectSocket cleanup](self, "cleanup");
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10011F508;
      block[3] = &unk_100718448;
      block[4] = self;
      dispatch_sync((dispatch_queue_t)v5, block);
      objc_release(v5);
    }
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWOpenConnectSocket;
  -[DLWLowSocket dealloc](&v6, "dealloc");
}
