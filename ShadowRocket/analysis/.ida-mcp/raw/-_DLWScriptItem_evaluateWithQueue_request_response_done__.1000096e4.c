// -[DLWScriptItem evaluateWithQueue:request:response:done:] @ 0x1000096e4
id __cdecl -[DLWScriptItem evaluateWithQueue:request:response:done:](
        DLWScriptItem *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x23
  id v12; // x22
  id v13; // x20
  void *v14; // x0
  id v15; // x24
  id v16; // x24
  id v17; // x22
  id v18; // x23
  void *v19; // x21
  id v20; // x24
  _QWORD v22[4]; // [xsp+8h] [xbp-88h] BYREF
  id v23; // [xsp+28h] [xbp-68h]
  id v24; // [xsp+30h] [xbp-60h]
  id v25; // [xsp+38h] [xbp-58h]
  id v26; // [xsp+40h] [xbp-50h] BYREF
  id location; // [xsp+48h] [xbp-48h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a4);
  v12 = objc_retain(a5);
  v13 = objc_retain(a6);
  objc_initWeak(&location, self);
  if ( v12 )
    v14 = v12;
  else
    v14 = v11;
  v15 = objc_retain(v14);
  v22[0] = _NSConcreteStackBlock;
  v22[1] = 3254779904LL;
  v22[2] = sub_10000987C;
  v22[3] = &unk_100718608;
  objc_copyWeak(&v26, &location);
  v16 = objc_retain(v15);
  v23 = v16;
  v17 = objc_retain(v12);
  v24 = v17;
  v18 = objc_retain(v11);
  v25 = v18;
  objc_msgSend(v16, "startWithScript:queue:done:block:", self, v10, v13, v22);
  v19 = v25;
  v20 = objc_retain(v16);
  objc_release(v19);
  objc_release(v24);
  objc_release(v23);
  objc_release(v20);
  objc_destroyWeak(&v26);
  objc_destroyWeak(&location);
  objc_release(v13);
  objc_release(v17);
  objc_release(v18);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v20);
}
