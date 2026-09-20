// -[DLWDoqSocket notifyDidFailQueryId:] @ 0x1001cd180 size=0xcc
void __cdecl -[DLWDoqSocket notifyDidFailQueryId:](DLWDoqSocket *self, SEL a2, unsigned __int16 a3)
{
  DLWDNSSocketDelegate *v5; // x0
  DLWDNSSocketDelegate *v6; // x19
  OS_dispatch_queue *v7; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h]
  DLWDoqSocket *v10; // [xsp+30h] [xbp-30h]
  unsigned __int16 v11; // [xsp+38h] [xbp-28h]

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket delegate](self, "delegate"));
  v6 = v5;
  if ( v5 && (objc_opt_respondsToSelector(v5, "dnsSocket:didFailQueryId:") & 1) != 0 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1001CD24C;
    block[3] = &unk_100718E70;
    v9 = objc_retain(v6);
    v10 = self;
    v11 = a3;
    dispatch_async((dispatch_queue_t)v7, block);
    objc_release(v7);
    objc_release(v9);
  }
  objc_release(v6);
}