// -[DLWDNSCryptSocket scheduleCertificateRefreshAfter:] @ 0x10007d47c size=0x138
void __cdecl -[DLWDNSCryptSocket scheduleCertificateRefreshAfter:](DLWDNSCryptSocket *self, SEL a2, double a3)
{
  DLWDispatchTimer *v5; // x20
  DLWDispatchTimer *v6; // x21
  OS_dispatch_queue *v7; // x20
  DLWDispatchTimer *v8; // x21
  DLWDispatchTimer *v9; // x19
  void **v10; // [xsp+0h] [xbp-60h] BYREF
  __int64 v11; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-50h]
  void *v13; // [xsp+18h] [xbp-48h]
  id v14; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateRefreshTimer](self, "certificateRefreshTimer"));
  objc_release(v5);
  if ( !v5 )
  {
    objc_initWeak(&location, self);
    v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v10 = _NSConcreteStackBlock;
    v11 = 3254779904LL;
    v12 = sub_10007D5D8;
    v13 = &unk_100718478;
    objc_copyWeak(&v14, &location);
    v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, &v10);
    -[DLWDNSCryptSocket setCertificateRefreshTimer:](self, "setCertificateRefreshTimer:", v8, v10, v11, v12, v13);
    objc_release(v8);
    objc_release(v7);
    objc_destroyWeak(&v14);
    objc_destroyWeak(&location);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket certificateRefreshTimer](self, "certificateRefreshTimer"));
  -[DLWDispatchTimer startAfterAdaptive:](v9, "startAfterAdaptive:", (unsigned __int64)(fmax(a3, 0.0) * 1000000000.0));
  objc_release(v9);
}