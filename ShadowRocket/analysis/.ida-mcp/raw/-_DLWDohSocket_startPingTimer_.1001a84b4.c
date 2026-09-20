// -[DLWDohSocket startPingTimer] @ 0x1001a84b4 size=0x140
void __cdecl -[DLWDohSocket startPingTimer](DLWDohSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x21
  int v4; // w20
  unsigned __int8 v5; // w21
  DLWDispatchTimer *v6; // x22
  OS_dispatch_queue *v7; // x23
  DLWDispatchTimer *v8; // x22
  DLWDispatchTimer *v9; // x0
  DLWDispatchTimer *v10; // x19
  __int64 v11; // x2
  _QWORD v12[5]; // [xsp+0h] [xbp-60h] BYREF
  int v13; // [xsp+28h] [xbp-38h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v4 = -[DLWDNSServer keepAliveTimeout](v3, "keepAliveTimeout");
  objc_release(v3);
  v5 = -[DLWDNSBaseSocket keepAlive](self, "keepAlive");
  if ( (v5 & 1) != 0 || v4 >= 5 )
  {
    v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v12[0] = _NSConcreteStackBlock;
    v12[1] = 3254779904LL;
    v12[2] = sub_1001A85F4;
    v12[3] = &unk_100719848;
    v12[4] = self;
    v13 = 24;
    v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, v12);
    -[DLWDohSocket setPingTimer:](self, "setPingTimer:", v8);
    objc_release(v8);
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket pingTimer](self, "pingTimer"));
    v10 = v9;
    if ( (v5 & (v4 < 5)) != 0 )
      v11 = 30000000000LL;
    else
      v11 = 1000000000LL * (unsigned int)v4;
    -[DLWDispatchTimer repeatInterval:](v9, "repeatInterval:", v11);
    objc_release(v10);
  }
}