// -[FMDatabaseQueue checkpoint:name:logFrameCount:checkpointCount:error:] @ 0x10023e08c
bool __cdecl -[FMDatabaseQueue checkpoint:name:logFrameCount:checkpointCount:error:](
        FMDatabaseQueue *self,
        SEL a2,
        int a3,
        id a4,
        int *a5,
        int *a6,
        id *a7)
{
  id v12; // x0
  NSObject *queue; // x24
  id v14; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-A8h] BYREF
  id v17; // [xsp+30h] [xbp-80h]
  __int64 *v18; // [xsp+38h] [xbp-78h]
  int *v19; // [xsp+40h] [xbp-70h]
  int *v20; // [xsp+48h] [xbp-68h]
  id *v21; // [xsp+50h] [xbp-60h]
  int v22; // [xsp+58h] [xbp-58h]
  __int64 v23; // [xsp+60h] [xbp-50h] BYREF
  __int64 *v24; // [xsp+68h] [xbp-48h]
  __int64 v25; // [xsp+70h] [xbp-40h]

  v12 = objc_retain(a4);
  v23 = 0;
  v24 = &v23;
  v25 = 0x2020000000LL;
  queue = (NSObject *)self->_queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10023E168;
  block[3] = &unk_10071EC68;
  v22 = a3;
  block[4] = self;
  v17 = v12;
  v18 = &v23;
  v19 = a5;
  v20 = a6;
  v21 = a7;
  v14 = objc_retain(v12);
  dispatch_sync(queue, block);
  LOBYTE(a6) = *((_BYTE *)v24 + 24);
  objc_release(v17);
  objc_release(v14);
  _Block_object_dispose(&v23, 8);
  return (char)a6;
}
