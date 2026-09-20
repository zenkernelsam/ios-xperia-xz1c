// -[DLWRoutingManager reloadWithName:block:] @ 0x10014a6b0
void __cdecl -[DLWRoutingManager reloadWithName:block:](DLWRoutingManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  DLWLogger *v8; // x22
  OS_dispatch_queue *v9; // x22
  id v10; // x20
  id v11; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v13; // [xsp+30h] [xbp-30h]
  id v14; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v8, "log:format:", 3, CFSTR("route manager async reload"));
    objc_release(v8);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10014A7D0;
  block[3] = &unk_10071AEA0;
  block[4] = self;
  v13 = v6;
  v14 = v7;
  v10 = objc_retain(v7);
  v11 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v9, block);
  objc_release(v9);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  objc_release(v11);
}
