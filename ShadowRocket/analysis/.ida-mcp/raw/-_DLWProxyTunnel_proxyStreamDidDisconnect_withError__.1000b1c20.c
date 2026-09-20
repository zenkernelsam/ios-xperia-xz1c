// -[DLWProxyTunnel proxyStreamDidDisconnect:withError:] @ 0x1000b1c20 size=0xb4
void __cdecl -[DLWProxyTunnel proxyStreamDidDisconnect:withError:](DLWProxyTunnel *self, SEL a2, id a3, id a4)
{
  void *v5; // x20
  OS_dispatch_queue *v6; // x21
  id v7; // x19
  _QWORD v8[5]; // [xsp+0h] [xbp-50h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "uuid"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_1000B1CD4;
  v8[3] = &unk_1007186A0;
  v8[4] = self;
  v9 = v5;
  v7 = objc_retain(v5);
  dispatch_async((dispatch_queue_t)v6, v8);
  objc_release(v6);
  objc_release(v9);
  objc_release(v7);
}