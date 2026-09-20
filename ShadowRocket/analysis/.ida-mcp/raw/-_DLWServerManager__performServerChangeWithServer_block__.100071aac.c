// -[DLWServerManager _performServerChangeWithServer:block:] @ 0x100071aac
void __cdecl -[DLWServerManager _performServerChangeWithServer:block:](DLWServerManager *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  id v6; // x19
  _QWORD v7[4]; // [xsp+0h] [xbp-40h] BYREF
  id v8; // [xsp+20h] [xbp-20h]
  id v9; // [xsp+28h] [xbp-18h]

  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_100071B60;
  v7[3] = &unk_100718418;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v5 = objc_retain(v8);
  v6 = objc_retain(v9);
  dispatch_async((dispatch_queue_t)&_dispatch_main_q, v7);
  objc_release(v8);
  objc_release(v9);
  objc_release(v5);
  objc_release(v6);
}
