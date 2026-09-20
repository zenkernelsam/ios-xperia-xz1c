// -[DLWHysteriaSession writePayload:streamId:number:isDatagram:] @ 0x1001a2624 size=0x118
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHysteriaSession writePayload:streamId:number:isDatagram:](
        DLWHysteriaSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  _BOOL8 v6; // x21
  __int64 v8; // x23
  id v10; // x19
  DLWHysteriaWritePacket *v11; // x21
  OS_dispatch_queue *v12; // x20
  DLWHysteriaWritePacket *v13; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v15; // [xsp+28h] [xbp-48h]
  id v16; // [xsp+30h] [xbp-40h] BYREF
  id location; // [xsp+38h] [xbp-38h] BYREF

  v6 = a6;
  v8 = *(_QWORD *)&a4;
  v10 = objc_retain(a3);
  objc_initWeak(&location, self);
  v11 = -[DLWHysteriaWritePacket initWithData:streamId:number:datagram:](
          objc_alloc(&OBJC_CLASS___DLWHysteriaWritePacket),
          "initWithData:streamId:number:datagram:",
          v10,
          v8,
          a5,
          v6);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001A2750;
  block[3] = &unk_100718F80;
  objc_copyWeak(&v16, &location);
  v15 = v11;
  v13 = objc_retain(v11);
  dispatch_async((dispatch_queue_t)v12, block);
  objc_release(v12);
  objc_release(v15);
  objc_release(v13);
  objc_destroyWeak(&v16);
  objc_destroyWeak(&location);
  objc_release(v10);
}