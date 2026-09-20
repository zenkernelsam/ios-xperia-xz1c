// -[DLWRoutingManager routingType] @ 0x10014c450
signed __int64 __cdecl -[DLWRoutingManager routingType](DLWRoutingManager *self, SEL a2)
{
  signed __int64 v3; // x19
  OS_dispatch_queue *v4; // x20
  _QWORD v6[6]; // [xsp+0h] [xbp-60h] BYREF
  __int64 v7; // [xsp+30h] [xbp-30h] BYREF
  __int64 *v8; // [xsp+38h] [xbp-28h]
  __int64 v9; // [xsp+40h] [xbp-20h]

  v7 = 0;
  v8 = &v7;
  v9 = 0x2020000000LL;
  if ( dispatch_get_specific(self->IsOnTargetQueueKey) )
  {
    v3 = -[DLWRoutingManager parseRoutingType](self, "parseRoutingType");
    v8[3] = v3;
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
    v6[0] = _NSConcreteStackBlock;
    v6[1] = 3254779904LL;
    v6[2] = sub_10014C534;
    v6[3] = &unk_100718970;
    v6[4] = self;
    v6[5] = &v7;
    dispatch_sync((dispatch_queue_t)v4, v6);
    objc_release(v4);
    v3 = v8[3];
  }
  _Block_object_dispose(&v7, 8);
  return v3;
}
