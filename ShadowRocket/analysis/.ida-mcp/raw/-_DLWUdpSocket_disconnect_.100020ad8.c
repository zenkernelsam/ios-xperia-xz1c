// -[DLWUdpSocket disconnect] @ 0x100020ad8
void __cdecl -[DLWUdpSocket disconnect](DLWUdpSocket *self, SEL a2)
{
  _QWORD *v3; // x19
  OS_dispatch_queue *v4; // x20
  _QWORD v5[5]; // [xsp+8h] [xbp-38h] BYREF

  v5[0] = _NSConcreteStackBlock;
  v5[1] = 3254779904LL;
  v5[2] = sub_100020B80;
  v5[3] = &unk_100718448;
  v5[4] = self;
  v3 = objc_retainBlock(v5);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    ((void (__fastcall *)(_QWORD *))v3[2])(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
    dispatch_sync((dispatch_queue_t)v4, v3);
    objc_release(v4);
  }
  objc_release(v3);
}
