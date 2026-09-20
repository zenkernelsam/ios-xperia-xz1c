// -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:] @ 0x1000e00e0 size=0x178
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        bool a6,
        int a7)
{
  __int64 v7; // x22
  _BOOL8 v8; // x23
  void (__fastcall **v12)(id, id, _BOOL8, _QWORD); // x19
  id v13; // x20
  id v14; // x21
  OS_dispatch_queue *v15; // x0
  NSObject *v16; // x24
  OS_dispatch_queue *v17; // x0
  OS_dispatch_queue *v18; // x26
  void *specific; // x25
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v21; // [xsp+28h] [xbp-58h]
  id v22; // [xsp+30h] [xbp-50h]
  int v23; // [xsp+38h] [xbp-48h]
  bool v24; // [xsp+3Ch] [xbp-44h]

  v7 = *(_QWORD *)&a7;
  v8 = a6;
  v12 = (void (__fastcall **)(id, id, _BOOL8, _QWORD))objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retain(a5);
  if ( v12 )
  {
    if ( v13 )
      v15 = (OS_dispatch_queue *)objc_retain(v13);
    else
      v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
    v16 = (NSObject *)v15;
    v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
    v18 = v17;
    if ( v16 == (NSObject *)v17 )
    {
      specific = dispatch_get_specific(self->IsOnSocketQueueOrTargetQueueKey);
      objc_release(v18);
      if ( specific )
      {
        v12[2](v12, v14, v8, v7);
        goto LABEL_10;
      }
    }
    else
    {
      objc_release(v17);
    }
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000E0258;
    block[3] = &unk_100719070;
    v22 = objc_retain(v12);
    v21 = objc_retain(v14);
    v24 = v8;
    v23 = v7;
    dispatch_async(v16, block);
    objc_release(v21);
    objc_release(v22);
LABEL_10:
    objc_release(v16);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}