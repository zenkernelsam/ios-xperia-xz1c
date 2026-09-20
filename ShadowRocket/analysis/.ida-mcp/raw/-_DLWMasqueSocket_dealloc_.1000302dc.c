// -[DLWMasqueSocket dealloc] @ 0x1000302dc
void __cdecl -[DLWMasqueSocket dealloc](DLWMasqueSocket *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  objc_super v4; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  if ( dispatch_get_specific(self->super.IsOnTargetQueueKey) )
  {
    -[DLWMasqueSocket cleanup](self, "cleanup");
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100030394;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_sync((dispatch_queue_t)v3, block);
    objc_release(v3);
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWMasqueSocket;
  -[DLWLowSocket dealloc](&v4, "dealloc");
}
