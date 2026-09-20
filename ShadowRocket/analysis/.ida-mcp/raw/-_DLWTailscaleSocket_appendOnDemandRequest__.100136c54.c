// -[DLWTailscaleSocket appendOnDemandRequest:] @ 0x100136c54
void __cdecl -[DLWTailscaleSocket appendOnDemandRequest:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableArray *onDemandRequests; // x0
  NSMutableArray *v6; // x0
  NSMutableArray *v7; // x8
  unsigned __int64 v8; // x24
  dispatch_time_t v9; // x21
  OS_dispatch_queue *v10; // x22
  __int64 v11; // x0
  __int64 v12; // x0
  id v13; // x21
  _QWORD v14[6]; // [xsp+0h] [xbp-60h] BYREF

  v4 = objc_retain(a3);
  onDemandRequests = self->_onDemandRequests;
  if ( !onDemandRequests )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    v7 = self->_onDemandRequests;
    self->_onDemandRequests = v6;
    objc_release(v7);
    v8 = self->_onDemandRequestGeneration + 1;
    self->_onDemandRequestGeneration = v8;
    v9 = dispatch_time(0, 10000000000LL);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    v14[0] = _NSConcreteStackBlock;
    v14[1] = 3254779904LL;
    v14[2] = sub_100136DFC;
    v14[3] = &unk_100718800;
    v14[4] = self;
    v14[5] = v8;
    dispatch_after(v9, (dispatch_queue_t)v10, v14);
    objc_release(v10);
    onDemandRequests = self->_onDemandRequests;
  }
  if ( (unsigned __int64)-[NSMutableArray count](onDemandRequests, "count") < 0x40 )
  {
    -[NSMutableArray addObject:](self->_onDemandRequests, "addObject:", v4);
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
  }
  else
  {
    v11 = objc_opt_class(&OBJC_CLASS___DLWDNSQuery);
    if ( (objc_opt_isKindOfClass(v4, v11) & 1) != 0 )
    {
      objc_msgSend(v4, "cancel");
    }
    else
    {
      v12 = objc_opt_class(&OBJC_CLASS___NSData);
      if ( (objc_opt_isKindOfClass(v4, v12) & 1) != 0 )
      {
        v13 = objc_retain(v4);
        if ( (unsigned int)objc_msgSend(v13, "isIPv6Packet") )
          -[DLWLowSocket resetLocalPacket6:](self, "resetLocalPacket6:", v13);
        else
          -[DLWLowSocket resetLocalPacket:](self, "resetLocalPacket:", v13);
        objc_release(v13);
      }
    }
  }
  objc_release(v4);
}
