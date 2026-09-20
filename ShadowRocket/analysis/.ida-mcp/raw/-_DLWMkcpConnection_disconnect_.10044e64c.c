// -[DLWMkcpConnection disconnect] @ 0x10044e64c
void __cdecl -[DLWMkcpConnection disconnect](DLWMkcpConnection *self, SEL a2)
{
  _QWORD *v3; // x19
  OS_dispatch_queue *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_10044E6F4;
  v5[3] = &unk_100718448;
  v5[4] = self;
  v3 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
    dispatch_sync((dispatch_queue_t)v4, v3);
    objc_release(v4);
  }
  objc_release(v3);
}
