// -[DLWRoutingManager reloadWithForce:block:] @ 0x10014a44c
void __cdecl -[DLWRoutingManager reloadWithForce:block:](DLWRoutingManager *self, SEL a2, bool a3, id a4)
{
  id v6; // x21
  DLWLogger *v7; // x22
  OS_dispatch_queue *v8; // x22
  id v9; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v11; // [xsp+30h] [xbp-30h]
  bool v12; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("route manager async reload block"));
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10014A544;
  block[3] = &unk_10071C1D0;
  v12 = a3;
  block[4] = self;
  v11 = v6;
  v9 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v8, block);
  objc_release(v8);
  objc_release(v11);
  objc_release(v9);
}
