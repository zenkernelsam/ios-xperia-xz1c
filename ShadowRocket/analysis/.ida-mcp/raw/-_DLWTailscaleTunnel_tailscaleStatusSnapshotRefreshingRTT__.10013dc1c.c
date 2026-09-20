// -[DLWTailscaleTunnel tailscaleStatusSnapshotRefreshingRTT:] @ 0x10013dc1c size=0xec
id __cdecl -[DLWTailscaleTunnel tailscaleStatusSnapshotRefreshingRTT:](DLWTailscaleTunnel *self, SEL a2, bool a3)
{
  OS_dispatch_queue *v5; // x21
  void *v6; // x0
  id v7; // x19
  _QWORD block[6]; // [xsp+8h] [xbp-88h] BYREF
  bool v10; // [xsp+38h] [xbp-58h]
  __int64 v11; // [xsp+40h] [xbp-50h] BYREF
  __int64 *v12; // [xsp+48h] [xbp-48h]
  __int64 v13; // [xsp+50h] [xbp-40h]
  __int64 (__fastcall *v14)(); // [xsp+58h] [xbp-38h]
  __int64 (__fastcall *v15)(); // [xsp+60h] [xbp-30h]
  id v16; // [xsp+68h] [xbp-28h]

  v11 = 0;
  v12 = &v11;
  v13 = 0x3032000000LL;
  v14 = sub_10013DD20;
  v15 = sub_10013DD30;
  v16 = 0;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10013DD38;
  block[3] = &unk_10071BFA0;
  v10 = a3;
  block[4] = self;
  block[5] = &v11;
  dispatch_sync((dispatch_queue_t)v5, block);
  objc_release(v5);
  if ( v12[5] )
    v6 = (void *)v12[5];
  else
    v6 = (void *)__NSDictionary0__;
  v7 = objc_retain(v6);
  _Block_object_dispose(&v11, 8);
  objc_release(v16);
  return objc_autoreleaseReturnValue(v7);
}