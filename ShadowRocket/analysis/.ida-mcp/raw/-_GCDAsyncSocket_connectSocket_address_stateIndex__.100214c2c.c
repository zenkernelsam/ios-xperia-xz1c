// -[GCDAsyncSocket connectSocket:address:stateIndex:] @ 0x100214c2c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[GCDAsyncSocket connectSocket:address:stateIndex:](GCDAsyncSocket *self, SEL a2, int a3, id a4, int a5)
{
  __int64 v6; // x21
  id v8; // x19
  OS_dispatch_queue *v9; // x23
  int v10; // w24
  NSObject *v11; // x22
  OS_dispatch_queue *v12; // x21
  _QWORD v13[4]; // [xsp+0h] [xbp-80h] BYREF
  id v14; // [xsp+20h] [xbp-60h]
  id v15; // [xsp+28h] [xbp-58h]
  id v16; // [xsp+30h] [xbp-50h] BYREF
  int v17; // [xsp+38h] [xbp-48h]
  int v18; // [xsp+3Ch] [xbp-44h]
  char v19; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a4);
  if ( -[GCDAsyncSocket isConnected](self, "isConnected") )
  {
    -[GCDAsyncSocket closeSocket:](self, "closeSocket:", v6);
  }
  else
  {
    objc_initWeak(&location, self);
    v9 = objc_retain(self->socketQueue);
    v10 = (LOBYTE(self->config) >> 4) & 1;
    v11 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v13[0] = _NSConcreteStackBlock;
    v13[1] = 3254779904LL;
    v13[2] = sub_100214D6C;
    v13[3] = &unk_10071E448;
    v17 = v6;
    v19 = v10;
    v14 = objc_retain(v8);
    v15 = v9;
    v12 = objc_retain(v9);
    objc_copyWeak(&v16, &location);
    v18 = a5;
    dispatch_async(v11, v13);
    objc_destroyWeak(&v16);
    objc_release(v15);
    objc_release(v14);
    objc_release(v12);
    objc_release(v11);
    objc_destroyWeak(&location);
  }
  objc_release(v8);
}
