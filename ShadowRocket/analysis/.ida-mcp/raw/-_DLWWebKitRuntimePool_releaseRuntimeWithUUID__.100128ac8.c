// -[DLWWebKitRuntimePool releaseRuntimeWithUUID:] @ 0x100128ac8
void __cdecl -[DLWWebKitRuntimePool releaseRuntimeWithUUID:](DLWWebKitRuntimePool *self, SEL a2, id a3)
{
  id v4; // x19
  OS_dispatch_queue *v5; // x21
  _QWORD v6[5]; // [xsp+0h] [xbp-50h] BYREF
  id v7; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool queue](self, "queue"));
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_100128B78;
    v6[3] = &unk_1007186A0;
    v6[4] = self;
    v7 = objc_retain(v4);
    dispatch_async((dispatch_queue_t)v5, v6);
    objc_release(v5);
    objc_release(v7);
  }
  objc_release(v4);
}
