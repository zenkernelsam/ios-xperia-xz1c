// -[DLWDohSocket notifyDidReceiveData:] @ 0x1001a8d30 size=0x1a8
void __cdecl -[DLWDohSocket notifyDidReceiveData:](DLWDohSocket *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableIndexSet *v5; // x21
  unsigned int v6; // w22
  NSMutableIndexSet *v7; // x21
  NSMutableIndexSet *v8; // x21
  DLWDNSSocketDelegate *v9; // x21
  OS_dispatch_queue *v10; // x22
  _QWORD v11[4]; // [xsp+0h] [xbp-60h] BYREF
  id v12; // [xsp+20h] [xbp-40h]
  DLWDohSocket *v13; // [xsp+28h] [xbp-38h]
  id v14; // [xsp+30h] [xbp-30h]
  unsigned __int16 v15; // [xsp+3Eh] [xbp-22h] BYREF

  v4 = objc_retain(a3);
  ++self->_h2Query;
  v15 = 0;
  objc_msgSend(v4, "getBytes:length:", &v15, 2);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
  v6 = (unsigned int)-[NSMutableIndexSet containsIndex:](v5, "containsIndex:", v15);
  objc_release(v5);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket querySet](self, "querySet"));
    -[NSMutableIndexSet removeIndex:](v7, "removeIndex:", v15);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket h3QuerySet](self, "h3QuerySet"));
    -[NSMutableIndexSet removeIndex:](v8, "removeIndex:", v15);
    objc_release(v8);
    self->flags |= 0x2000u;
    -[DLWDNSBaseSocket setRxPackets:](
      self,
      "setRxPackets:",
      (char *)-[DLWDNSBaseSocket rxPackets](self, "rxPackets") + 1);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
    if ( v9 && -[DLWDNSBaseSocket connected](self, "connected") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v11[0] = _NSConcreteStackBlock;
      v11[1] = 3254779904LL;
      v11[2] = sub_1001A8ED8;
      v11[3] = &unk_100718890;
      v12 = objc_retain(v9);
      v13 = self;
      v14 = objc_retain(v4);
      dispatch_async((dispatch_queue_t)v10, v11);
      objc_release(v10);
      objc_release(v14);
      objc_release(v12);
    }
    objc_release(v9);
  }
  objc_release(v4);
}