// -[DLWRoutingManager useServer:] @ 0x100149f68
void __cdecl -[DLWRoutingManager useServer:](DLWRoutingManager *self, SEL a2, id a3)
{
  id v4; // x19
  void ***v5; // x21
  OS_dispatch_queue *v6; // x20
  void **v7; // [xsp+0h] [xbp-50h] BYREF
  __int64 v8; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v9)(); // [xsp+10h] [xbp-40h]
  void *v10; // [xsp+18h] [xbp-38h]
  DLWRoutingManager *v11; // [xsp+20h] [xbp-30h]
  id v12; // [xsp+28h] [xbp-28h]

  v7 = _NSConcreteStackBlock;
  v8 = 3254779904LL;
  v9 = sub_10014A03C;
  v10 = &unk_1007186A0;
  v11 = self;
  v4 = objc_retain(objc_retain(a3));
  v12 = v4;
  v5 = objc_retainBlock(&v7);
  if ( dispatch_get_specific(self->IsOnTargetQueueKey) )
  {
    ((void (__fastcall *)(void ***))v5[2])(v5);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue", v7, v8, v9, v10, v11));
    dispatch_sync((dispatch_queue_t)v6, v5);
    objc_release(v6);
  }
  objc_release(v5);
  objc_release(v12);
  objc_release(v4);
}
