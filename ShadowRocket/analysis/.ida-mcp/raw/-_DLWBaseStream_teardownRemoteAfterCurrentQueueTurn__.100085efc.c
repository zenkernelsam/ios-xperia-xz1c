// -[DLWBaseStream teardownRemoteAfterCurrentQueueTurn:] @ 0x100085efc
void __cdecl -[DLWBaseStream teardownRemoteAfterCurrentQueueTurn:](DLWBaseStream *self, SEL a2, id a3)
{
  id v4; // x19
  OS_dispatch_queue *v5; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-38h] BYREF
  id v7; // [xsp+28h] [xbp-18h]

  v4 = objc_retain(a3);
  objc_msgSend(v4, "setDelegate:", 0);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  if ( v5 )
  {
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100085FB4;
    block[3] = &unk_100718448;
    v7 = objc_retain(v4);
    dispatch_async((dispatch_queue_t)v5, block);
    objc_release(v7);
  }
  else
  {
    objc_msgSend(v4, "teardown");
  }
  objc_release(v5);
  objc_release(v4);
}
