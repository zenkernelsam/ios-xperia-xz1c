// -[DLWMuxManager muxConnectionDidDisconnect:withError:] @ 0x10000de60
void __cdecl -[DLWMuxManager muxConnectionDidDisconnect:withError:](DLWMuxManager *self, SEL a2, id a3, id a4)
{
  id v5; // x19
  OS_dispatch_queue *v6; // x21
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  v5 = objc_retain(a3);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
    v7[0] = _NSConcreteStackBlock;
    v7[1] = 3254779904LL;
    v7[2] = sub_10000DF10;
    v7[3] = &unk_1007186A0;
    v7[4] = self;
    v8 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v6, v7);
    objc_release(v6);
    objc_release(v8);
  }
  objc_release(v5);
}
