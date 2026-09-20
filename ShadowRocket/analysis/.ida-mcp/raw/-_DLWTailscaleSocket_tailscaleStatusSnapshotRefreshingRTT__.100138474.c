// -[DLWTailscaleSocket tailscaleStatusSnapshotRefreshingRTT:] @ 0x100138474
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWTailscaleSocket tailscaleStatusSnapshotRefreshingRTT:](DLWTailscaleSocket *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x19
  OS_dispatch_queue *v6; // x21
  void *v7; // x0
  id v8; // x19
  _QWORD block[6]; // [xsp+8h] [xbp-88h] BYREF
  bool v10; // [xsp+38h] [xbp-58h]
  __int64 v11; // [xsp+40h] [xbp-50h] BYREF
  __int64 *v12; // [xsp+48h] [xbp-48h]
  __int64 v13; // [xsp+50h] [xbp-40h]
  __int64 (__fastcall *v14)(); // [xsp+58h] [xbp-38h]
  __int64 (__fastcall *v15)(); // [xsp+60h] [xbp-30h]
  id v16; // [xsp+68h] [xbp-28h]

  v3 = a3;
  if ( dispatch_get_specific(self->super.IsOnTargetQueueKey) )
    return objc_autoreleaseReturnValue(
             objc_retainAutoreleasedReturnValue(
               -[DLWTailscaleSocket tailscaleStatusSnapshotOnQueueRefreshingRTT:](
                 self,
                 "tailscaleStatusSnapshotOnQueueRefreshingRTT:",
                 v3)));
  v11 = 0;
  v12 = &v11;
  v13 = 0x3032000000LL;
  v14 = sub_1001385B0;
  v15 = sub_1001385C0;
  v16 = 0;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001385C8;
  block[3] = &unk_10071BFA0;
  block[4] = self;
  block[5] = &v11;
  v10 = v3;
  dispatch_sync((dispatch_queue_t)v6, block);
  objc_release(v6);
  if ( v12[5] )
    v7 = (void *)v12[5];
  else
    v7 = (void *)__NSDictionary0__;
  v8 = objc_retain(v7);
  _Block_object_dispose(&v11, 8);
  objc_release(v16);
  return objc_autoreleaseReturnValue(v8);
}
