// -[DLWSSHSession closeStreamWithId:isDatagram:] @ 0x1000e8f00 size=0xfc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSSHSession closeStreamWithId:isDatagram:](DLWSSHSession *self, SEL a2, unsigned int a3, bool a4)
{
  _BOOL8 v4; // x21
  __int64 v5; // x19
  DLWSSHWritePacket *v7; // x21
  OS_dispatch_queue *v8; // x20
  DLWSSHWritePacket *v9; // x19
  _QWORD v10[4]; // [xsp+0h] [xbp-60h] BYREF
  id v11; // [xsp+20h] [xbp-40h]
  id v12; // [xsp+28h] [xbp-38h] BYREF
  int v13; // [xsp+30h] [xbp-30h]
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = a4;
  v5 = *(_QWORD *)&a3;
  objc_initWeak(&location, self);
  v7 = -[DLWSSHWritePacket initWithData:streamId:number:datagram:](
         objc_alloc(&OBJC_CLASS___DLWSSHWritePacket),
         "initWithData:streamId:number:datagram:",
         0,
         v5,
         0x7FFFFFFFFFFFFFFFLL,
         v4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_1000E9010;
  v10[3] = &unk_1007189D0;
  objc_copyWeak(&v12, &location);
  v13 = v5;
  v11 = v7;
  v9 = objc_retain(v7);
  dispatch_async((dispatch_queue_t)v8, v10);
  objc_release(v8);
  objc_release(v11);
  objc_release(v9);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&location);
}