// -[DLWTailscaleSocket scheduleRegisterFollowupRetry] @ 0x100132610
void __cdecl -[DLWTailscaleSocket scheduleRegisterFollowupRetry](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x21
  OS_dispatch_queue *v5; // x20
  DLWDispatchTimer *v6; // x21
  DLWDispatchTimer *v7; // x19
  void **v8; // [xsp+0h] [xbp-50h] BYREF
  __int64 v9; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-40h]
  void *v11; // [xsp+18h] [xbp-38h]
  id v12; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  if ( -[NSString length](self->_registerFollowupURL, "length")
    && self->_tc
    && self->_sessionStarted
    && !self->_sessionDealloc
    && self->_controlConnection
    && self->_controlHTTPUpgraded
    && !self->_mapSent )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket registerFollowupTimer](self, "registerFollowupTimer"));
    objc_release(v3);
    if ( !v3 )
    {
      objc_initWeak(&location, self);
      v4 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
      v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v8 = _NSConcreteStackBlock;
      v9 = 3254779904LL;
      v10 = sub_1001327EC;
      v11 = &unk_100718478;
      objc_copyWeak(&v12, &location);
      v6 = -[DLWDispatchTimer initWithQueue:eventHandler:](v4, "initWithQueue:eventHandler:", v5, &v8);
      -[DLWTailscaleSocket setRegisterFollowupTimer:](self, "setRegisterFollowupTimer:", v6, v8, v9, v10, v11);
      objc_release(v6);
      objc_release(v5);
      objc_destroyWeak(&v12);
      objc_destroyWeak(&location);
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket registerFollowupTimer](self, "registerFollowupTimer"));
    -[DLWDispatchTimer startAfterAdaptive:](v7, "startAfterAdaptive:", 5000000000LL);
    objc_release(v7);
  }
  else
  {
    -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
  }
}
