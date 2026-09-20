// -[DLWSnellSession writePayload:streamId:number:isDatagram:] @ 0x10004bc48 size=0xe4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSnellSession writePayload:streamId:number:isDatagram:](
        DLWSnellSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  __int64 v6; // x20
  id v8; // x22
  __int64 v9; // x1
  void *v10; // x21
  OS_dispatch_queue *v11; // x20
  id v12; // x19
  _QWORD v13[5]; // [xsp+0h] [xbp-50h] BYREF
  id v14; // [xsp+28h] [xbp-28h]

  if ( !a6 )
  {
    v6 = *(_QWORD *)&a4;
    v8 = objc_retain(a3);
    v10 = (void *)objc_opt_new(&OBJC_CLASS___DLWSnellWritePacket, v9);
    objc_msgSend(v10, "setData:", v8);
    objc_release(v8);
    objc_msgSend(v10, "setStreamId:", v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_10004BD2C;
    v13[3] = &unk_1007186A0;
    v13[4] = self;
    v14 = v10;
    v12 = objc_retain(v10);
    dispatch_async((dispatch_queue_t)v11, v13);
    objc_release(v11);
    objc_release(v14);
    objc_release(v12);
  }
}