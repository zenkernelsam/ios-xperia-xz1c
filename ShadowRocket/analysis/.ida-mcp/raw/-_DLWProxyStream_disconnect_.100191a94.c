// -[DLWProxyStream disconnect] @ 0x100191a94
void __cdecl -[DLWProxyStream disconnect](DLWProxyStream *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
  {
    -[DLWProxyStream close](self, "close");
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100191B34;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v3, block);
    objc_release(v3);
  }
}
