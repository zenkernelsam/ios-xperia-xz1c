// -[DLWTailscaleSocket setLowPowerMode:] @ 0x10012d864
void __cdecl -[DLWTailscaleSocket setLowPowerMode:](DLWTailscaleSocket *self, SEL a2, bool a3)
{
  OS_dispatch_queue *v5; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v7; // [xsp+28h] [xbp-38h] BYREF
  bool v8; // [xsp+30h] [xbp-30h]
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10012D92C;
  block[3] = &unk_10071BEB0;
  objc_copyWeak(&v7, &location);
  v8 = a3;
  dispatch_async((dispatch_queue_t)v5, block);
  objc_release(v5);
  objc_destroyWeak(&v7);
  objc_destroyWeak(&location);
}
