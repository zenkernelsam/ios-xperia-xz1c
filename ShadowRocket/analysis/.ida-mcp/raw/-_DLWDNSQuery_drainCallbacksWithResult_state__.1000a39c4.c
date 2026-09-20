// -[DLWDNSQuery drainCallbacksWithResult:state:] @ 0x1000a39c4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDNSQuery drainCallbacksWithResult:state:](DLWDNSQuery *self, SEL a2, id a3, int a4)
{
  __int64 v4; // x20
  id v6; // x19
  NSMutableArray *v7; // x21
  void *v8; // x23
  NSMutableArray *v9; // x21
  _BOOL8 v10; // x22
  void *v11; // x23
  void *v12; // x24
  NSObject *v13; // x25
  _QWORD block[4]; // [xsp+8h] [xbp-98h] BYREF
  id v15; // [xsp+28h] [xbp-78h]
  id v16; // [xsp+30h] [xbp-70h]
  int v17; // [xsp+38h] [xbp-68h]
  bool v18; // [xsp+3Ch] [xbp-64h]

  v4 = *(_QWORD *)&a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
  v8 = -[NSMutableArray count](v7, "count");
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery callbacks](self, "callbacks"));
    -[DLWDNSQuery setCallbacks:](self, "setCallbacks:", 0);
    v10 = -[DLWDNSQuery preferIPv6](self, "preferIPv6");
    while ( -[NSMutableArray count](v9, "count") )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[NSMutableArray lastObject](v9, "lastObject"));
      -[NSMutableArray removeLastObject](v9, "removeLastObject");
      v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "block"));
      if ( v12 )
      {
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "queue"));
        if ( v13 )
        {
          block[0] = _NSConcreteStackBlock;
          block[1] = 3254779904LL;
          block[2] = sub_1000A3B84;
          block[3] = &unk_100719070;
          v16 = objc_retain(v12);
          v15 = objc_retain(v6);
          v18 = v10;
          v17 = v4;
          dispatch_async(v13, block);
          objc_release(v15);
          objc_release(v16);
        }
        else
        {
          (*((void (__fastcall **)(void *, id, _BOOL8, __int64))v12 + 2))(v12, v6, v10, v4);
        }
        objc_release(v13);
      }
      objc_release(v12);
      objc_release(v11);
    }
    objc_release(v9);
  }
  objc_release(v6);
}
