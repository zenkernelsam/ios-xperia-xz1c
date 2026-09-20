// -[DLWMuxSession resumeIdleTimer] @ 0x1000bc214 size=0x234
void __cdecl -[DLWMuxSession resumeIdleTimer](DLWMuxSession *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x20
  DLWLogger *v5; // x20
  NSString *v6; // x19
  DLWDispatchTimer *v7; // x21
  OS_dispatch_queue *v8; // x20
  DLWDispatchTimer *v9; // x21
  DLWDispatchTimer *v10; // x20
  DLWLogger *v11; // x20
  NSString *v12; // x19
  _QWORD v13[4]; // [xsp+10h] [xbp-50h] BYREF
  id v14; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  if ( !-[DLWMuxSession skipIdleTimer](self, "skipIdleTimer") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
    objc_release(v3);
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
      -[DLWDispatchTimer startAfter:](v4, "startAfter:", 1000000000 * self->_idleTimeout);
      objc_release(v4);
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("mux session <%@> resume idle timer"), v6);
        objc_release(v6);
        objc_release(v5);
      }
    }
    else
    {
      v7 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
      v13[0] = _NSConcreteStackBlock;
      v13[1] = 3254779904LL;
      v13[2] = sub_1000BC470;
      v13[3] = &unk_100718478;
      objc_copyWeak(&v14, &location);
      v9 = -[DLWDispatchTimer initWithQueue:eventHandler:](v7, "initWithQueue:eventHandler:", v8, v13);
      -[DLWMuxSession setIdleTimer:](self, "setIdleTimer:", v9);
      objc_release(v9);
      objc_release(v8);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession idleTimer](self, "idleTimer"));
      -[DLWDispatchTimer startAfter:](v10, "startAfter:", 1000000000 * self->_idleTimeout);
      objc_release(v10);
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
        -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("mux session <%@> start idle timer"), v12);
        objc_release(v12);
        objc_release(v11);
      }
      objc_destroyWeak(&v14);
    }
  }
  objc_destroyWeak(&location);
}