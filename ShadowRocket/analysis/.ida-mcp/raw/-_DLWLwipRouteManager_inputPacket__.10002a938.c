// -[DLWLwipRouteManager inputPacket:] @ 0x10002a938
void __cdecl -[DLWLwipRouteManager inputPacket:](DLWLwipRouteManager *self, SEL a2, id a3)
{
  id v4; // x0
  NSObject *queue; // x20
  id v6; // x19
  _QWORD v7[4]; // [xsp+0h] [xbp-40h] BYREF
  id v8; // [xsp+20h] [xbp-20h]
  DLWLwipRouteManager *v9; // [xsp+28h] [xbp-18h]

  v4 = objc_retain(a3);
  queue = (NSObject *)self->queue;
  v7[0] = _NSConcreteStackBlock;
  v7[1] = 3254779904LL;
  v7[2] = sub_10002A9BC;
  v7[3] = &unk_1007186A0;
  v8 = v4;
  v9 = self;
  v6 = objc_retain(v4);
  dispatch_async(queue, v7);
  objc_release(v8);
  objc_release(v6);
}
