// -[DLWGroupTester restartTest] @ 0x100163d04
void __cdecl -[DLWGroupTester restartTest](DLWGroupTester *self, SEL a2)
{
  OS_dispatch_queue *v3; // x19
  _QWORD v4[4]; // [xsp+0h] [xbp-40h] BYREF
  id v5; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester queue](self, "queue"));
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_100163DBC;
  v4[3] = &unk_100718478;
  objc_copyWeak(&v5, &location);
  dispatch_async((dispatch_queue_t)v3, v4);
  objc_release(v3);
  objc_destroyWeak(&v5);
  objc_destroyWeak(&location);
}
