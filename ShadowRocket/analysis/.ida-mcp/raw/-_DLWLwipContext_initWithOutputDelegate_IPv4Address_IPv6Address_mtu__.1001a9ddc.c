// -[DLWLwipContext initWithOutputDelegate:IPv4Address:IPv6Address:mtu:] @ 0x1001a9ddc
DLWLwipContext *__cdecl -[DLWLwipContext initWithOutputDelegate:IPv4Address:IPv6Address:mtu:](
        DLWLwipContext *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int16 a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  DLWLwipContext *v13; // x0
  DLWLwipContext *v14; // x22
  NSData *v15; // x0
  NSData *IPv4Address; // x8
  NSData *v17; // x0
  NSData *IPv6Address; // x8
  __int64 v19; // x0
  OS_dispatch_queue *v20; // x0
  OS_dispatch_queue *queue; // x8
  __int64 v22; // x0
  __int64 v23; // x1
  NSObject *v24; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v27; // [xsp+28h] [xbp-48h]
  objc_super v28; // [xsp+30h] [xbp-40h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v28.receiver = self;
  v28.super_class = (Class)&OBJC_CLASS___DLWLwipContext;
  v13 = -[DLWLwipContext init](&v28, "init");
  v14 = v13;
  if ( v13 )
  {
    objc_storeWeak((id *)&v13->_outputDelegate, v10);
    v15 = (NSData *)objc_msgSend(v11, "copy");
    IPv4Address = v14->_IPv4Address;
    v14->_IPv4Address = v15;
    objc_release(IPv4Address);
    v17 = (NSData *)objc_msgSend(v12, "copy");
    IPv6Address = v14->_IPv6Address;
    v14->_IPv6Address = v17;
    objc_release(IPv6Address);
    v14->_mtu = a6;
    v14->_tcpFlowLock._os_unfair_lock_opaque = 0;
    v20 = (OS_dispatch_queue *)objc_retainAutoreleasedReturnValue((id)sub_1000B81E8(v19));
    queue = v14->_queue;
    v14->_queue = v20;
    objc_release(queue);
    if ( (unsigned int)sub_1000B8268(v22, v23) )
    {
      -[DLWLwipContext setupNetif](v14, "setupNetif");
    }
    else
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext queue](v14, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1001A9F5C;
      block[3] = &unk_100718448;
      v27 = objc_retain(v14);
      dispatch_sync(v24, block);
      objc_release(v24);
      objc_release(v27);
    }
  }
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  return v14;
}
