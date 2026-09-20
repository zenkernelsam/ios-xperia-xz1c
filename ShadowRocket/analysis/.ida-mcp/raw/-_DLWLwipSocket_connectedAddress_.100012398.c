// -[DLWLwipSocket connectedAddress] @ 0x100012398 size=0xac
NSData *__cdecl -[DLWLwipSocket connectedAddress](DLWLwipSocket *self, SEL a2)
{
  id v2; // x19
  _QWORD v4[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v5; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v6; // [xsp+38h] [xbp-38h]
  __int64 v7; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v8)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v9)(); // [xsp+50h] [xbp-20h]
  id v10; // [xsp+58h] [xbp-18h]

  v5 = 0;
  v6 = &v5;
  v7 = 0x3032000000LL;
  v8 = sub_10000EA6C;
  v9 = sub_10000EA7C;
  v10 = 0;
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_10001245C;
  v4[3] = &unk_100718970;
  v4[4] = self;
  v4[5] = &v5;
  -[DLWLwipSocket performBlock:](self, "performBlock:", v4);
  v2 = objc_retain((id)v6[5]);
  _Block_object_dispose(&v5, 8);
  objc_release(v10);
  return (NSData *)objc_autoreleaseReturnValue(v2);
}