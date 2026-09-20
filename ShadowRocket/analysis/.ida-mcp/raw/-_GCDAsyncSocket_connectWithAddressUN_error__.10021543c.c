// -[GCDAsyncSocket connectWithAddressUN:error:] @ 0x10021543c
bool __cdecl -[GCDAsyncSocket connectWithAddressUN:error:](GCDAsyncSocket *self, SEL a2, id a3, id *a4)
{
  id v6; // x19
  int v7; // w0
  int v8; // w20
  int stateIndex; // w23
  OS_dispatch_queue *v10; // x21
  NSObject *v11; // x22
  OS_dispatch_queue *v12; // x21
  _QWORD v14[4]; // [xsp+0h] [xbp-80h] BYREF
  id v15; // [xsp+20h] [xbp-60h]
  id v16; // [xsp+28h] [xbp-58h]
  id v17; // [xsp+30h] [xbp-50h] BYREF
  int v18; // [xsp+38h] [xbp-48h]
  int v19; // [xsp+3Ch] [xbp-44h]
  id location; // [xsp+40h] [xbp-40h] BYREF
  int v21; // [xsp+48h] [xbp-38h] BYREF
  int v22; // [xsp+4Ch] [xbp-34h] BYREF

  v6 = objc_retain(a3);
  v7 = socket(1, 1, 0);
  v8 = v7;
  self->socketUN = v7;
  if ( v7 == -1 )
  {
    if ( a4 )
      *a4 = objc_autorelease(
              objc_retainAutoreleasedReturnValue(
                -[GCDAsyncSocket errorWithErrno:reason:](
                  self,
                  "errorWithErrno:reason:",
                  (unsigned int)*__error(),
                  CFSTR("Error in socket() function"))));
  }
  else
  {
    v22 = 1;
    setsockopt(v7, 0xFFFF, 4, &v22, 4u);
    v21 = 1;
    setsockopt(v8, 0xFFFF, 4130, &v21, 4u);
    stateIndex = self->stateIndex;
    objc_initWeak(&location, self);
    v10 = objc_retain(self->socketQueue);
    v11 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v14[0] = _NSConcreteStackBlock;
    v14[1] = 3254779904LL;
    v14[2] = sub_1002155EC;
    v14[3] = &unk_10071B5D8;
    v18 = v8;
    v15 = objc_retain(v6);
    v16 = v10;
    v12 = objc_retain(v10);
    objc_copyWeak(&v17, &location);
    v19 = stateIndex;
    dispatch_async(v11, v14);
    objc_destroyWeak(&v17);
    objc_release(v16);
    objc_release(v15);
    objc_release(v12);
    objc_release(v11);
    objc_destroyWeak(&location);
  }
  objc_release(v6);
  return v8 != -1;
}
