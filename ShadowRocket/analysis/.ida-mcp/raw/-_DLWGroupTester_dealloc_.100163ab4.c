// -[DLWGroupTester dealloc] @ 0x100163ab4
void __cdecl -[DLWGroupTester dealloc](DLWGroupTester *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  objc_super v4; // [xsp+8h] [xbp-48h] BYREF
  _QWORD block[5]; // [xsp+18h] [xbp-38h] BYREF

  if ( (-[DLWGroupTester flags](self, "flags") & 1) == 0 )
  {
    -[DLWGroupTester setFlags:](self, "setFlags:", (unsigned int)-[DLWGroupTester flags](self, "flags") | 2);
    if ( dispatch_get_specific(&off_10071CC38) == &off_10071CC38 )
    {
      -[DLWGroupTester _cleanup](self, "_cleanup");
    }
    else
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_100163B88;
      block[3] = &unk_100718448;
      block[4] = self;
      dispatch_sync((dispatch_queue_t)v3, block);
      objc_release(v3);
    }
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWGroupTester;
  -[DLWGroupTester dealloc](&v4, "dealloc");
}
