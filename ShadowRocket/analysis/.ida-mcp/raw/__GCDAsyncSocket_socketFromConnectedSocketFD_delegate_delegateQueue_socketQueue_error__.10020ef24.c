// +[GCDAsyncSocket socketFromConnectedSocketFD:delegate:delegateQueue:socketQueue:error:] @ 0x10020ef24 size=0x140
id __cdecl +[GCDAsyncSocket socketFromConnectedSocketFD:delegate:delegateQueue:socketQueue:error:](
        id a1,
        SEL a2,
        int a3,
        id a4,
        id a5,
        id a6,
        id *a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  _QWORD *v15; // x0
  NSObject *v16; // x24
  _QWORD *v17; // x22
  void *v18; // x0
  id v19; // x23
  _QWORD v21[4]; // [xsp+0h] [xbp-90h] BYREF
  id v22; // [xsp+20h] [xbp-70h]
  __int64 *v23; // [xsp+28h] [xbp-68h]
  id *v24; // [xsp+30h] [xbp-60h]
  int v25; // [xsp+38h] [xbp-58h]
  __int64 v26; // [xsp+40h] [xbp-50h] BYREF
  __int64 *v27; // [xsp+48h] [xbp-48h]
  __int64 v28; // [xsp+50h] [xbp-40h]
  char v29; // [xsp+58h] [xbp-38h]

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v26 = 0;
  v27 = &v26;
  v28 = 0x2020000000LL;
  v29 = 0;
  v15 = objc_msgSend(
          objc_alloc((Class)objc_msgSend(a1, "class")),
          "initWithDelegate:delegateQueue:socketQueue:",
          v12,
          v13,
          v14);
  v16 = (NSObject *)v15[12];
  v21[0] = _NSConcreteStackBlock;
  v21[1] = 3254779904LL;
  v21[2] = sub_10020F07C;
  v21[3] = &unk_10071E188;
  v25 = a3;
  v23 = &v26;
  v24 = a7;
  v22 = v15;
  v17 = objc_retain(v15);
  dispatch_sync(v16, v21);
  if ( *((_BYTE *)v27 + 24) )
    v18 = 0;
  else
    v18 = v17;
  v19 = objc_retain(v18);
  objc_release(v22);
  objc_release(v17);
  _Block_object_dispose(&v26, 8);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return objc_autoreleaseReturnValue(v19);
}