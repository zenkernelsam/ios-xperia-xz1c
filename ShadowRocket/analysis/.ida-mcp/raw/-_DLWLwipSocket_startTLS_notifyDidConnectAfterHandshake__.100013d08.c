// -[DLWLwipSocket startTLS:notifyDidConnectAfterHandshake:] @ 0x100013d08
void __cdecl -[DLWLwipSocket startTLS:notifyDidConnectAfterHandshake:](DLWLwipSocket *self, SEL a2, id a3, bool a4)
{
  void *v6; // x0
  void *v7; // x21
  id v8; // x22
  NSObject *socketQueue; // x21
  id v10; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v12; // [xsp+30h] [xbp-30h]
  bool v13; // [xsp+38h] [xbp-28h]

  v6 = objc_msgSend(a3, "copy");
  v7 = v6;
  if ( !v6 )
    v6 = (void *)__NSDictionary0__;
  v8 = objc_retain(v6);
  objc_release(v7);
  socketQueue = (NSObject *)self->socketQueue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100013DC8;
  block[3] = &unk_100718BB0;
  v13 = a4;
  block[4] = self;
  v12 = v8;
  v10 = objc_retain(v8);
  dispatch_async(socketQueue, block);
  objc_release(v12);
  objc_release(v10);
}
