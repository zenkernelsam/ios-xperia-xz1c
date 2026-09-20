// -[DLWHysteriaSession notifyDidCloseWithStreamId:] @ 0x10019f844 size=0x1cc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWHysteriaSession notifyDidCloseWithStreamId:](DLWHysteriaSession *self, SEL a2, unsigned int a3)
{
  __int64 v3; // x22
  NSNumber *v5; // x19
  NSMutableDictionary *v6; // x23
  _BYTE *v7; // x21
  NSMutableDictionary *v8; // x23
  NSMutableDictionary *v9; // x23
  NSNumber *v10; // x24
  DLWHysteriaWritePacket *currentWrite; // x2
  OS_dispatch_queue *v12; // x22
  _QWORD block[5]; // [xsp+8h] [xbp-68h] BYREF
  objc_super v14; // [xsp+30h] [xbp-40h] BYREF

  v3 = *(_QWORD *)&a3;
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", v5));
  objc_release(v6);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession map](self, "map"));
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v5);
    objc_release(v8);
    if ( v7[24] == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWHysteriaSession smap](self, "smap"));
      v10 = objc_retainAutoreleasedReturnValue(
              +[NSNumber numberWithUnsignedInt:](
                &OBJC_CLASS___NSNumber,
                "numberWithUnsignedInt:",
                *((unsigned int *)v7 + 2)));
      -[NSMutableDictionary removeObjectForKey:](v9, "removeObjectForKey:", v10);
      objc_release(v10);
      objc_release(v9);
    }
    v14.receiver = self;
    v14.super_class = (Class)&OBJC_CLASS___DLWHysteriaSession;
    -[DLWMuxWindowSession notifyDidCloseWithStreamId:](&v14, "notifyDidCloseWithStreamId:", v3);
  }
  currentWrite = self->currentWrite;
  if ( currentWrite && currentWrite->streamId == (_DWORD)v3 )
  {
    if ( currentWrite->bytesDone && !currentWrite->datagram )
    {
      -[NSMutableArray addObject:](self->ackQueue, "addObject:");
      currentWrite = self->currentWrite;
    }
    self->currentWrite = 0;
    objc_release(currentWrite);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10019FA10;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)v12, block);
    objc_release(v12);
  }
  objc_release(v7);
  objc_release(v5);
}