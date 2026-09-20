// -[DLWDotSocket notifyDidReceiveData:] @ 0x100177878 size=0xfc
void __cdecl -[DLWDotSocket notifyDidReceiveData:](DLWDotSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDNSSocketDelegate *v5; // x20
  OS_dispatch_queue *v6; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  DLWDotSocket *v9; // [xsp+30h] [xbp-30h]
  id v10; // [xsp+38h] [xbp-28h]

  v4 = objc_retain(a3);
  -[DLWDNSBaseSocket setRxPackets:](self, "setRxPackets:", (char *)-[DLWDNSBaseSocket rxPackets](self, "rxPackets") + 1);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  if ( v5 && -[DLWDNSBaseSocket connected](self, "connected") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100177974;
    block[3] = &unk_100718890;
    v8 = objc_retain(v5);
    v9 = self;
    v10 = objc_retain(v4);
    dispatch_async((dispatch_queue_t)v6, block);
    objc_release(v6);
    objc_release(v10);
    objc_release(v8);
  }
  objc_release(v5);
  objc_release(v4);
}