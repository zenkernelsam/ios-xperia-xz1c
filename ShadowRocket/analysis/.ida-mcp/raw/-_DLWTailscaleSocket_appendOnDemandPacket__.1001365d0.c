// -[DLWTailscaleSocket appendOnDemandPacket:] @ 0x1001365d0
void __cdecl -[DLWTailscaleSocket appendOnDemandPacket:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *onDemandPackets; // x0
  NSMutableArray *v6; // x0
  NSMutableArray *v7; // x8
  unsigned __int64 v8; // x24
  dispatch_time_t v9; // x21
  OS_dispatch_queue *v10; // x22
  _QWORD v11[6]; // [xsp+0h] [xbp-60h] BYREF

  v4 = objc_retain(a3);
  onDemandPackets = self->_onDemandPackets;
  if ( !onDemandPackets )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    v7 = self->_onDemandPackets;
    self->_onDemandPackets = v6;
    objc_release(v7);
    v8 = self->_onDemandPacketGeneration + 1;
    self->_onDemandPacketGeneration = v8;
    v9 = dispatch_time(0, 10000000000LL);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    v11[0] = _NSConcreteStackBlock;
    v11[1] = 3254779904LL;
    v11[2] = sub_100136724;
    v11[3] = &unk_100718800;
    v11[4] = self;
    v11[5] = v8;
    dispatch_after(v9, (dispatch_queue_t)v10, v11);
    objc_release(v10);
    onDemandPackets = self->_onDemandPackets;
  }
  if ( (unsigned __int64)-[NSMutableArray count](onDemandPackets, "count") < 0x40 )
  {
    -[NSMutableArray addObject:](self->_onDemandPackets, "addObject:", v4);
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
  }
  else if ( (unsigned int)objc_msgSend(v4, "isIPv6Packet") )
  {
    -[DLWLowSocket resetLocalPacket6:](self, "resetLocalPacket6:", v4);
  }
  else
  {
    -[DLWLowSocket resetLocalPacket:](self, "resetLocalPacket:", v4);
  }
  objc_release(v4);
}
