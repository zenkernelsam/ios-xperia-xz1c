// -[DLWAnyTLSSession writePayload:streamId:number:isDatagram:] @ 0x10004a118 size=0x108
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWAnyTLSSession writePayload:streamId:number:isDatagram:](
        DLWAnyTLSSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  __int64 v7; // x22
  id v9; // x19
  DLWAnyTLSWritePacket *v10; // x21
  OS_dispatch_queue *v11; // x20
  DLWAnyTLSWritePacket *v12; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v14; // [xsp+28h] [xbp-38h]
  id v15; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v7 = *(_QWORD *)&a4;
  v9 = objc_retain(a3);
  objc_initWeak(&location, self);
  v10 = -[DLWAnyTLSWritePacket initWithData:streamId:number:](
          objc_alloc(&OBJC_CLASS___DLWAnyTLSWritePacket),
          "initWithData:streamId:number:",
          v9,
          v7,
          a5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10004A234;
  block[3] = &unk_100718F80;
  objc_copyWeak(&v15, &location);
  v14 = v10;
  v12 = objc_retain(v10);
  dispatch_async((dispatch_queue_t)v11, block);
  objc_release(v11);
  objc_release(v14);
  objc_release(v12);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
  objc_release(v9);
}