// -[DLWUdpSocket setDelegate:synchronously:] @ 0x10002088c
void __cdecl -[DLWUdpSocket setDelegate:synchronously:](DLWUdpSocket *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x19
  void ***v7; // x20
  OS_dispatch_queue *v8; // x0
  OS_dispatch_queue *v9; // x22
  void **v10; // [xsp+0h] [xbp-50h] BYREF
  __int64 v11; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-40h]
  void *v13; // [xsp+18h] [xbp-38h]
  DLWUdpSocket *v14; // [xsp+20h] [xbp-30h]
  id v15; // [xsp+28h] [xbp-28h]

  v4 = a4;
  v10 = _NSConcreteStackBlock;
  v11 = 3254779904LL;
  v12 = sub_100020970;
  v13 = &unk_1007186A0;
  v14 = self;
  v6 = objc_retain(objc_retain(a3));
  v15 = v6;
  v7 = objc_retainBlock(&v10);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(void ***))v7[2])(v7);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue", v10, v11, v12, v13, v14));
    v9 = v8;
    if ( v4 )
      dispatch_sync((dispatch_queue_t)v8, v7);
    else
      dispatch_async((dispatch_queue_t)v8, v7);
    objc_release(v9);
  }
  objc_release(v7);
  objc_release(v15);
  objc_release(v6);
}
