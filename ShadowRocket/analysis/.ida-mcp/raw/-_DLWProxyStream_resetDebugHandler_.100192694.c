// -[DLWProxyStream resetDebugHandler] @ 0x100192694
void __cdecl -[DLWProxyStream resetDebugHandler](DLWProxyStream *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x21
  NSFileHandle *v5; // x19
  _QWORD v6[4]; // [xsp+0h] [xbp-50h] BYREF
  id v7; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  -[DLWProxyStream closeLogHandle](self, "closeLogHandle");
  v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWLogger logHandle](v3, "logHandle"));
  -[DLWProxyStream setLogHandle:](self, "setLogHandle:", v4);
  objc_release(v4);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream logHandle](self, "logHandle"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_1001927B0;
  v6[3] = &unk_10071CE60;
  objc_copyWeak(&v7, &location);
  -[NSFileHandle setReadabilityHandler:](v5, "setReadabilityHandler:", v6);
  objc_release(v5);
  objc_destroyWeak(&v7);
  objc_destroyWeak(&location);
}
