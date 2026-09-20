// -[DLWServer lowSocket] @ 0x100023bc0
DLWLowSocket *__cdecl -[DLWServer lowSocket](DLWServer *self, SEL a2)
{
  void *v3; // x0
  id v4; // x19
  _QWORD v6[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v7; // [xsp+30h] [xbp-40h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-38h]
  __int64 v9; // [xsp+40h] [xbp-30h]
  __int64 (__fastcall *v10)(); // [xsp+48h] [xbp-28h]
  __int64 (__fastcall *v11)(); // [xsp+50h] [xbp-20h]
  id v12; // [xsp+58h] [xbp-18h]

  if ( !-[DLWServer supportsL3](self, "supportsL3") )
    return (DLWLowSocket *)objc_autoreleaseReturnValue(0);
  v7 = 0;
  v8 = &v7;
  v9 = 0x3032000000LL;
  v10 = sub_100023CCC;
  v11 = sub_100023CDC;
  v12 = objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_1008013D0));
  v3 = (void *)v8[5];
  if ( !v3 )
  {
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_100023CE4;
    v6[3] = &unk_100718970;
    v6[4] = self;
    v6[5] = &v7;
    -[DLWServer performBlock:](self, "performBlock:", v6);
    objc_msgSend((id)v8[5], "start");
    v3 = (void *)v8[5];
  }
  v4 = objc_retain(v3);
  _Block_object_dispose(&v7, 8);
  objc_release(v12);
  return (DLWLowSocket *)objc_autoreleaseReturnValue(v4);
}
