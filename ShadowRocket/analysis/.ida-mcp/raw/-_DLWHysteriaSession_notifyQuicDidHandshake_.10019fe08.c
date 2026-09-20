// -[DLWHysteriaSession notifyQuicDidHandshake] @ 0x10019fe08 size=0x74
void __cdecl -[DLWHysteriaSession notifyQuicDidHandshake](DLWHysteriaSession *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10019FE7C;
  block[3] = &unk_100718448;
  block[4] = self;
  dispatch_async((dispatch_queue_t)v3, block);
  objc_release(v3);
}