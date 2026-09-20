// -[DLWRelaySocket notifyDelegateDidClose] @ 0x1000b26a0
void __cdecl -[DLWRelaySocket notifyDelegateDidClose](DLWRelaySocket *self, SEL a2)
{
  DLWRelaySocketDelegate *v3; // x19
  OS_dispatch_queue *v4; // x21
  _QWORD v5[4]; // [xsp+0h] [xbp-50h] BYREF
  id v6; // [xsp+20h] [xbp-30h]
  DLWRelaySocket *v7; // [xsp+28h] [xbp-28h]

  if ( !-[DLWRelaySocket didNotifyClose](self, "didNotifyClose") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
    if ( v3 )
    {
      -[DLWRelaySocket setDidNotifyClose:](self, "setDidNotifyClose:", 1);
      v4 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
      v5[0] = _NSConcreteStackBlock;
      v5[1] = 3254779904LL;
      v5[2] = sub_1000B2768;
      v5[3] = &unk_1007186A0;
      v6 = objc_retain(v3);
      v7 = self;
      dispatch_async((dispatch_queue_t)v4, v5);
      objc_release(v4);
      objc_release(v6);
    }
    objc_release(v3);
  }
}
