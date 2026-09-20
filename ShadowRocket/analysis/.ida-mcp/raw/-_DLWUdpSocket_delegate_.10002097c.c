// -[DLWUdpSocket delegate] @ 0x10002097c
DLWUdpSocketDelegate *__cdecl -[DLWUdpSocket delegate](DLWUdpSocket *self, SEL a2)
{
  OS_dispatch_queue *v4; // x20
  id v5; // x19
  _QWORD v6[6]; // [xsp+0h] [xbp-80h] BYREF
  __int64 v7; // [xsp+30h] [xbp-50h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-48h]
  __int64 v9; // [xsp+40h] [xbp-40h]
  __int64 (__fastcall *v10)(); // [xsp+48h] [xbp-38h]
  __int64 (__fastcall *v11)(); // [xsp+50h] [xbp-30h]
  id v12; // [xsp+58h] [xbp-28h]

  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    return (DLWUdpSocketDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->delegate));
  v7 = 0;
  v8 = &v7;
  v9 = 0x3032000000LL;
  v10 = sub_100020A84;
  v11 = sub_100020A94;
  v12 = 0;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  v6[0] = _NSConcreteStackBlock;
  v6[1] = 3254779904LL;
  v6[2] = sub_100020A9C;
  v6[3] = &unk_100718970;
  v6[4] = self;
  v6[5] = &v7;
  dispatch_sync((dispatch_queue_t)v4, v6);
  objc_release(v4);
  v5 = objc_retain((id)v8[5]);
  _Block_object_dispose(&v7, 8);
  objc_release(v12);
  return (DLWUdpSocketDelegate *)objc_autoreleaseReturnValue(v5);
}
