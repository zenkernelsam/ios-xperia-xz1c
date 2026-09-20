// -[GCDAsyncSocket progressOfWriteReturningTag:bytesDone:total:] @ 0x10021d834
float __cdecl -[GCDAsyncSocket progressOfWriteReturningTag:bytesDone:total:](
        GCDAsyncSocket *self,
        SEL a2,
        signed __int64 *a3,
        unsigned __int64 *a4,
        unsigned __int64 *a5)
{
  _QWORD *v6; // x20
  float v7; // s8
  _QWORD v9[9]; // [xsp+8h] [xbp-88h] BYREF
  __int64 v10; // [xsp+50h] [xbp-40h] BYREF
  float *v11; // [xsp+58h] [xbp-38h]
  __int64 v12; // [xsp+60h] [xbp-30h]
  int v13; // [xsp+68h] [xbp-28h]

  v10 = 0;
  v11 = (float *)&v10;
  v12 = 0x2020000000LL;
  v13 = 0;
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_10021D91C;
  v9[3] = &unk_100719788;
  v9[6] = a3;
  v9[7] = a4;
  v9[8] = a5;
  v9[4] = self;
  v9[5] = &v10;
  v6 = objc_retainBlock(v9);
  if ( dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey) )
    ((void (__fastcall *)(_QWORD *))v6[2])(v6);
  else
    dispatch_sync((dispatch_queue_t)self->socketQueue, v6);
  v7 = v11[6];
  objc_release(v6);
  _Block_object_dispose(&v10, 8);
  return v7;
}
