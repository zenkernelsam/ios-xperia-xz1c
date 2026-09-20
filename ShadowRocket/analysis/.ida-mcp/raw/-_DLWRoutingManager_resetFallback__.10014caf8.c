// -[DLWRoutingManager resetFallback:] @ 0x10014caf8
void __cdecl -[DLWRoutingManager resetFallback:](DLWRoutingManager *self, SEL a2, bool a3)
{
  OS_dispatch_queue *v5; // x21
  _QWORD v6[5]; // [xsp+0h] [xbp-50h] BYREF
  bool v7; // [xsp+28h] [xbp-28h]

  v5 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_10014CB7C;
  v6[3] = &unk_1007183E8;
  v6[4] = self;
  v7 = a3;
  dispatch_async((dispatch_queue_t)v5, v6);
  objc_release(v5);
}
