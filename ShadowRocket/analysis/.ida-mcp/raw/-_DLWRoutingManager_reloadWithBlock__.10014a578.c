// -[DLWRoutingManager reloadWithBlock:] @ 0x10014a578
void __cdecl -[DLWRoutingManager reloadWithBlock:](DLWRoutingManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLogger *v5; // x21
  OS_dispatch_queue *v6; // x21
  id v7; // x19
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("route manager async reload"));
    objc_release(v5);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10014A668;
  v8[3] = &unk_100718418;
  v8[4] = self;
  v9 = v4;
  v7 = objc_retain(v4);
  dispatch_async((dispatch_queue_t)v6, v8);
  objc_release(v6);
  objc_release(v9);
  objc_release(v7);
}
