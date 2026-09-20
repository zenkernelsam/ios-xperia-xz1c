// -[DLWAnyTLSSession addStream:] @ 0x100049dd4 size=0x174
void __cdecl -[DLWAnyTLSSession addStream:](DLWAnyTLSSession *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned int v5; // w20
  unsigned int v6; // w23
  NSMutableIndexSet *v7; // x0
  NSMutableIndexSet *v8; // x22
  OS_dispatch_queue *v9; // x21
  void *v10; // x23
  NSMutableIndexSet *v11; // x0
  NSMutableIndexSet *v12; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v14; // [xsp+28h] [xbp-48h] BYREF
  unsigned int v15; // [xsp+30h] [xbp-40h]
  id location; // [xsp+38h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = (unsigned int)objc_msgSend(v4, "streamId");
  -[DLWMuxSession suspendIdleTimer](self, "suspendIdleTimer");
  v6 = self->flags & 5;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
  v8 = v7;
  if ( v6 == 1 )
  {
    -[NSMutableIndexSet addIndex:](v7, "addIndex:", v5);
    objc_release(v8);
    objc_initWeak(&location, self);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100049F5C;
    block[3] = &unk_100719818;
    objc_copyWeak(&v14, &location);
    v15 = v5;
    dispatch_async((dispatch_queue_t)v9, block);
    objc_release(v9);
    objc_destroyWeak(&v14);
    objc_destroyWeak(&location);
  }
  else
  {
    v10 = -[NSMutableIndexSet count](v7, "count");
    objc_release(v8);
    if ( v10 )
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queueStreamIds](self, "queueStreamIds"));
    else
      v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
    v12 = v11;
    -[NSMutableIndexSet addIndex:](v11, "addIndex:", v5);
    objc_release(v12);
  }
  objc_release(v4);
}