// -[DLWLowSocket invokeLookupBlock:onQueue:result:preferIPv6:state:] @ 0x1000274b0 size=0x148
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWLowSocket invokeLookupBlock:onQueue:result:preferIPv6:state:](
        DLWLowSocket *self,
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
  NSObject *v13; // x20
  id v14; // x21
  OS_dispatch_queue *v15; // x0
  OS_dispatch_queue *v16; // x25
  void *specific; // x24
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v19; // [xsp+28h] [xbp-58h]
  id v20; // [xsp+30h] [xbp-50h]
  int v21; // [xsp+38h] [xbp-48h]
  bool v22; // [xsp+3Ch] [xbp-44h]

  v7 = *(_QWORD *)&a7;
  v8 = a6;
  v12 = (void (__fastcall **)(id, id, _BOOL8, _QWORD))objc_retain(a3);
  v13 = (NSObject *)objc_retain(a4);
  v14 = objc_retain(a5);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v16 = v15;
  if ( v15 == (OS_dispatch_queue *)v13 )
  {
    specific = dispatch_get_specific(self->IsOnTargetQueueKey);
    objc_release(v16);
    if ( specific )
    {
      v12[2](v12, v14, v8, v7);
      goto LABEL_6;
    }
  }
  else
  {
    objc_release(v15);
  }
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000275F8;
  block[3] = &unk_100719070;
  v20 = objc_retain(v12);
  v19 = objc_retain(v14);
  v22 = v8;
  v21 = v7;
  dispatch_async(v13, block);
  objc_release(v19);
  objc_release(v20);
LABEL_6:
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
}