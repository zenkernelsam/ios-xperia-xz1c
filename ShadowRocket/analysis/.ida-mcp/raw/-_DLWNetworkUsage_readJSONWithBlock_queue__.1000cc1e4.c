// -[DLWNetworkUsage readJSONWithBlock:queue:] @ 0x1000cc1e4
void __cdecl -[DLWNetworkUsage readJSONWithBlock:queue:](DLWNetworkUsage *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  NSObject *queue; // x22
  id v9; // x20
  id v10; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v12; // [xsp+30h] [xbp-30h]
  id v13; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  queue = (NSObject *)self->queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000CC2A8;
  block[3] = &unk_10071AEA0;
  block[4] = self;
  v12 = v7;
  v13 = v6;
  v9 = objc_retain(v6);
  v10 = objc_retain(v7);
  dispatch_async(queue, block);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
  objc_release(v10);
}
