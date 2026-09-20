// -[DLWTailscaleSocket stop] @ 0x10012d254
void __cdecl -[DLWTailscaleSocket stop](DLWTailscaleSocket *self, SEL a2)
{
  DLWLogger *v3; // x20
  NSString *v4; // x21
  OS_dispatch_queue *v5; // x19
  _QWORD block[4]; // [xsp+10h] [xbp-50h] BYREF
  id v7; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("tailscale <%@> stop"), v4);
    objc_release(v4);
    objc_release(v3);
  }
  objc_initWeak(&location, self);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10012D37C;
  block[3] = &unk_100718478;
  objc_copyWeak(&v7, &location);
  dispatch_async((dispatch_queue_t)v5, block);
  objc_release(v5);
  objc_destroyWeak(&v7);
  objc_destroyWeak(&location);
}
