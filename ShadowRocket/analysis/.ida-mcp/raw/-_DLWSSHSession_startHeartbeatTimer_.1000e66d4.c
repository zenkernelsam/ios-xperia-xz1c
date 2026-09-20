// -[DLWSSHSession startHeartbeatTimer] @ 0x1000e66d4 size=0x17c
void __cdecl -[DLWSSHSession startHeartbeatTimer](DLWSSHSession *self, SEL a2)
{
  DLWServer *v3; // x20
  NSString *v4; // x21
  int v5; // w22
  int v6; // w8
  __int64 v7; // x20
  DLWDispatchTimer *v8; // x22
  OS_dispatch_queue *v9; // x21
  DLWDispatchTimer *v10; // x22
  _QWORD v11[4]; // [xsp+8h] [xbp-68h] BYREF
  id v12; // [xsp+28h] [xbp-48h] BYREF
  int v13; // [xsp+30h] [xbp-40h]
  int v14; // [xsp+34h] [xbp-3Ch]
  id location; // [xsp+38h] [xbp-38h] BYREF

  -[DLWSSHSession setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](self, "server"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v3, "keepalive"));
  v5 = -[NSString intValue](v4, "intValue");
  objc_release(v4);
  objc_release(v3);
  if ( v5 >= 60 )
    v6 = 60;
  else
    v6 = v5;
  if ( v6 <= 5 )
    v6 = 5;
  if ( v5 )
    v7 = (unsigned int)v6;
  else
    v7 = 30;
  ssh_session_keepalive_config(self->session, 0, v7);
  objc_initWeak(&location, self);
  v8 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1000E6878;
  v11[3] = &unk_1007198D8;
  objc_copyWeak(&v12, &location);
  v13 = 10 * v7;
  v14 = v7;
  v10 = -[DLWDispatchTimer initWithQueue:eventHandler:](v8, "initWithQueue:eventHandler:", v9, v11);
  -[DLWSSHSession setHeartbeatTimer:](self, "setHeartbeatTimer:", v10);
  objc_release(v10);
  objc_release(v9);
  -[DLWSSHSession scheduleHeartbeatTimerAfterSeconds:](self, "scheduleHeartbeatTimerAfterSeconds:", v7);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&location);
}