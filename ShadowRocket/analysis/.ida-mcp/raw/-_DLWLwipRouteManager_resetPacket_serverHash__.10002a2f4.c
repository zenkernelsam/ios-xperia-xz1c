// -[DLWLwipRouteManager resetPacket:serverHash:] @ 0x10002a2f4
void __cdecl -[DLWLwipRouteManager resetPacket:serverHash:](
        DLWLwipRouteManager *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v6; // x0
  NSObject *queue; // x21
  id v8; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+30h] [xbp-30h]
  unsigned __int64 v11; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  queue = (NSObject *)self->queue;
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10002A388;
  block[3] = &unk_100718920;
  block[4] = self;
  v10 = v6;
  v11 = a4;
  v8 = objc_retain(v6);
  dispatch_async(queue, block);
  objc_release(v10);
  objc_release(v8);
}
