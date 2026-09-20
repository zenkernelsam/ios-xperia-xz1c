// -[DLWXHTTPSession closeStreamWithId:isDatagram:] @ 0x10005d790 size=0x84
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTPSession closeStreamWithId:isDatagram:](DLWXHTTPSession *self, SEL a2, unsigned int a3, bool a4)
{
  OS_dispatch_queue *v6; // x21
  _QWORD v7[5]; // [xsp+0h] [xbp-50h] BYREF
  unsigned int v8; // [xsp+28h] [xbp-28h]

  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue", *(_QWORD *)&a3, a4));
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10005D814;
  v7[3] = &unk_100719848;
  v7[4] = self;
  v8 = a3;
  dispatch_async((dispatch_queue_t)v6, v7);
  objc_release(v6);
}