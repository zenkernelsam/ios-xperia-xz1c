// -[DLWLwipRouteManager handleAddress:server:completion:] @ 0x100029b70
void __cdecl -[DLWLwipRouteManager handleAddress:server:completion:](
        DLWLwipRouteManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x22
  id v9; // x20
  id v10; // x0
  NSObject *queue; // x19
  id v12; // x21
  id v13; // x22
  id v14; // x20
  _QWORD v15[4]; // [xsp+0h] [xbp-60h] BYREF
  id v16; // [xsp+20h] [xbp-40h]
  id v17; // [xsp+28h] [xbp-38h]
  DLWLwipRouteManager *v18; // [xsp+30h] [xbp-30h]
  id v19; // [xsp+38h] [xbp-28h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  queue = (NSObject *)self->queue;
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_100029C58;
  v15[3] = &unk_1007187A0;
  v16 = v9;
  v17 = v8;
  v18 = self;
  v19 = v10;
  v12 = objc_retain(v10);
  v13 = objc_retain(v8);
  v14 = objc_retain(v9);
  dispatch_async(queue, v15);
  objc_release(v19);
  objc_release(v17);
  objc_release(v16);
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
}
