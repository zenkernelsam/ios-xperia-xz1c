// -[DLWDNSCryptSocket scheduleCertificateFetchTimeout] @ 0x10007b4b4 size=0x118
void __cdecl -[DLWDNSCryptSocket scheduleCertificateFetchTimeout](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x21
  OS_dispatch_queue *v5; // x20
  DLWDispatchTimer *v6; // x21
  DLWDispatchTimer *v7; // x19
  void **v8; // [xsp+0h] [xbp-50h] BYREF
  __int64 v9; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-40h]
  void *v11; // [xsp+18h] [xbp-38h]
  id v12; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateFetchTimer](self, "certificateFetchTimer"));
  objc_release(v3);
  if ( !v3 )
  {
    objc_initWeak(&location, self);
    v4 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v8 = _NSConcreteStackBlock;
    v9 = 3254779904LL;
    v10 = sub_10007B5F0;
    v11 = &unk_100718478;
    objc_copyWeak(&v12, &location);
    v6 = -[DLWDispatchTimer initWithQueue:eventHandler:](v4, "initWithQueue:eventHandler:", v5, &v8);
    -[DLWDNSCryptSocket setCertificateFetchTimer:](self, "setCertificateFetchTimer:", v6, v8, v9, v10, v11);
    objc_release(v6);
    objc_release(v5);
    objc_destroyWeak(&v12);
    objc_destroyWeak(&location);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateFetchTimer](self, "certificateFetchTimer"));
  -[DLWDispatchTimer startAfterAdaptive:](v7, "startAfterAdaptive:", 3000000000LL);
  objc_release(v7);
}