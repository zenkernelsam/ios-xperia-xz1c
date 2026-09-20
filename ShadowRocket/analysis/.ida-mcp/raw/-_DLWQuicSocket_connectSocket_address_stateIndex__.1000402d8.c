// -[DLWQuicSocket connectSocket:address:stateIndex:] @ 0x1000402d8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWQuicSocket connectSocket:address:stateIndex:](DLWQuicSocket *self, SEL a2, int a3, id a4, int a5)
{
  __int64 v6; // x21
  id v8; // x19
  NSObject *v9; // x22
  _QWORD v10[4]; // [xsp+0h] [xbp-60h] BYREF
  id v11; // [xsp+20h] [xbp-40h]
  id v12; // [xsp+28h] [xbp-38h] BYREF
  int v13; // [xsp+30h] [xbp-30h]
  int v14; // [xsp+34h] [xbp-2Ch]
  id location; // [xsp+38h] [xbp-28h] BYREF

  v6 = *(_QWORD *)&a3;
  v8 = objc_retain(a4);
  if ( -[DLWQuicSocket isConnected](self, "isConnected") )
  {
    -[DLWQuicSocket closeSocket:](self, "closeSocket:", v6);
  }
  else
  {
    objc_initWeak(&location, self);
    v9 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_1000403DC;
    v10[3] = &unk_100719728;
    v11 = objc_retain(v8);
    v13 = v6;
    objc_copyWeak(&v12, &location);
    v14 = a5;
    dispatch_async(v9, v10);
    objc_destroyWeak(&v12);
    objc_release(v11);
    objc_release(v9);
    objc_destroyWeak(&location);
  }
  objc_release(v8);
}
