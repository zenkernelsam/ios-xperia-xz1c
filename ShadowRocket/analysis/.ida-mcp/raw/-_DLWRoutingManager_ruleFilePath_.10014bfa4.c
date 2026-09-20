// -[DLWRoutingManager ruleFilePath] @ 0x10014bfa4
id __cdecl -[DLWRoutingManager ruleFilePath](DLWRoutingManager *self, SEL a2)
{
  id v3; // x0
  OS_dispatch_queue *v4; // x8
  OS_dispatch_queue *v5; // x0
  OS_dispatch_queue *v6; // x20
  id v7; // x19
  _QWORD v9[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v10; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v11; // [xsp+38h] [xbp-38h]
  __int64 v12; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v13)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v14)(); // [xsp+50h] [xbp-20h]
  id v15; // [xsp+58h] [xbp-18h]

  v10 = 0;
  v11 = &v10;
  v12 = 0x3032000000LL;
  v13 = sub_10014BF44;
  v14 = sub_10014BF54;
  v15 = 0;
  if ( dispatch_get_specific(self->IsOnTargetQueueKey) )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager parseRuleFilePath](self, "parseRuleFilePath"));
    v4 = (OS_dispatch_queue *)v11[5];
    v11[5] = (__int64)v3;
    v5 = v4;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
    v9[0] = _NSConcreteStackBlock;
    v9[1] = 3254779904LL;
    v9[2] = sub_10014C0BC;
    v9[3] = &unk_100718970;
    v9[4] = self;
    v9[5] = &v10;
    dispatch_sync((dispatch_queue_t)v6, v9);
    v5 = v6;
  }
  objc_release(v5);
  v7 = objc_retain((id)v11[5]);
  _Block_object_dispose(&v10, 8);
  objc_release(v15);
  return objc_autoreleaseReturnValue(v7);
}
