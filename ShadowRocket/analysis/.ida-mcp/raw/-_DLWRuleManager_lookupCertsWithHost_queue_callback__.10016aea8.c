// -[DLWRuleManager lookupCertsWithHost:queue:callback:] @ 0x10016aea8
void __cdecl -[DLWRuleManager lookupCertsWithHost:queue:callback:](DLWRuleManager *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  NSObject *v9; // x20
  id v10; // x22
  DLWMitmItem *v11; // x21
  NSObject *v12; // x24
  id v13; // x22
  id v14; // x22
  _QWORD block[4]; // [xsp+8h] [xbp-B8h] BYREF
  id v16; // [xsp+28h] [xbp-98h]
  DLWRuleManager *v17; // [xsp+30h] [xbp-90h]
  id v18; // [xsp+38h] [xbp-88h]
  id v19; // [xsp+40h] [xbp-80h]
  id v20; // [xsp+48h] [xbp-78h] BYREF
  id location; // [xsp+50h] [xbp-70h] BYREF
  _QWORD v22[4]; // [xsp+58h] [xbp-68h] BYREF
  id v23; // [xsp+78h] [xbp-48h]

  v8 = objc_retain(a3);
  v9 = (NSObject *)objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mitm](self, "mitm"));
  if ( v11 )
  {
    objc_initWeak(&location, v11);
    v12 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10016B078;
    block[3] = &unk_10071CC90;
    objc_copyWeak(&v20, &location);
    v19 = v10;
    v16 = objc_retain(v9);
    v17 = self;
    v18 = objc_retain(v8);
    v13 = objc_retain(v10);
    dispatch_async(v12, block);
    objc_release(v12);
    objc_release(v18);
    objc_release(v19);
    objc_release(v16);
    objc_release(v13);
    objc_destroyWeak(&v20);
    objc_destroyWeak(&location);
  }
  else
  {
    v22[0] = _NSConcreteStackBlock;
    v22[1] = 3254779904LL;
    v22[2] = sub_10016B068;
    v22[3] = &unk_100718508;
    v23 = v10;
    v14 = objc_retain(v10);
    dispatch_async(v9, v22);
    objc_release(v23);
    objc_release(v14);
  }
  objc_release(v11);
  objc_release(v9);
  objc_release(v8);
}
