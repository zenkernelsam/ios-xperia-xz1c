// -[DLWLwipSocket completeFirstWriteRequest] @ 0x100013764 size=0x100
void __cdecl -[DLWLwipSocket completeFirstWriteRequest](DLWLwipSocket *self, SEL a2)
{
  void *v3; // x19
  void *v4; // x21
  id WeakRetained; // x0
  void *v6; // x22
  NSObject *delegateQueue; // x23
  _QWORD block[4]; // [xsp+8h] [xbp-68h] BYREF
  id v9; // [xsp+28h] [xbp-48h]
  DLWLwipSocket *v10; // [xsp+30h] [xbp-40h]
  void *v11; // [xsp+38h] [xbp-38h]

  if ( -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->writeQueue, "firstObject"));
    v4 = objc_msgSend(v3, "tag");
    -[NSMutableArray removeObjectAtIndex:](self->writeQueue, "removeObjectAtIndex:", 0);
    -[DLWLwipSocket restartWriteTimeout](self, "restartWriteTimeout");
    WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
    v6 = WeakRetained;
    if ( self->delegateQueue
      && WeakRetained
      && (objc_opt_respondsToSelector(WeakRetained, "lwipSocket:didWriteDataWithTag:") & 1) != 0 )
    {
      delegateQueue = (NSObject *)self->delegateQueue;
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100013864;
      block[3] = &unk_100718920;
      v9 = objc_retain(v6);
      v10 = self;
      v11 = v4;
      dispatch_async(delegateQueue, block);
      objc_release(v9);
    }
    objc_release(v6);
    objc_release(v3);
  }
}