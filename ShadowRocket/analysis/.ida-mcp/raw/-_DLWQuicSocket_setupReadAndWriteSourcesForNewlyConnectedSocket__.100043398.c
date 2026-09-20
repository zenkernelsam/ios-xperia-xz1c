// -[DLWQuicSocket setupReadAndWriteSourcesForNewlyConnectedSocket:] @ 0x100043398
void __cdecl -[DLWQuicSocket setupReadAndWriteSourcesForNewlyConnectedSocket:](DLWQuicSocket *self, SEL a2, int a3)
{
  uintptr_t v5; // x21
  OS_dispatch_source *v6; // x0
  OS_dispatch_source *readSource; // x8
  OS_dispatch_source *v8; // x0
  OS_dispatch_source *writeSource; // x8
  OS_dispatch_source *v10; // x21
  OS_dispatch_source *v11; // x21
  OS_dispatch_source *v12; // x0
  OS_dispatch_source *v13; // x0
  _QWORD v14[5]; // [xsp+8h] [xbp-128h] BYREF
  int v15; // [xsp+30h] [xbp-100h]
  _QWORD v16[5]; // [xsp+38h] [xbp-F8h] BYREF
  int v17; // [xsp+60h] [xbp-D0h]
  _QWORD v18[3]; // [xsp+68h] [xbp-C8h] BYREF
  int v19; // [xsp+80h] [xbp-B0h]
  _QWORD v20[4]; // [xsp+88h] [xbp-A8h] BYREF
  id v21; // [xsp+A8h] [xbp-88h] BYREF
  _QWORD handler[4]; // [xsp+B0h] [xbp-80h] BYREF
  id v23; // [xsp+D0h] [xbp-60h] BYREF
  id location; // [xsp+D8h] [xbp-58h] BYREF

  v5 = a3;
  v6 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_read,
                               a3,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  readSource = self->readSource;
  self->readSource = v6;
  objc_release(readSource);
  v8 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_write,
                               v5,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  writeSource = self->writeSource;
  self->writeSource = v8;
  objc_release(writeSource);
  objc_initWeak(&location, self);
  v10 = self->readSource;
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100043580;
  handler[3] = &unk_100718478;
  objc_copyWeak(&v23, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v10, handler);
  v11 = self->writeSource;
  v20[0] = _NSConcreteStackBlock;
  v20[1] = 3254779904LL;
  v20[2] = sub_1000435EC;
  v20[3] = &unk_100718478;
  objc_copyWeak(&v21, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v11, v20);
  v18[0] = 0;
  v18[1] = v18;
  v18[2] = 0x2020000000LL;
  v19 = 2;
  v12 = self->readSource;
  v16[0] = _NSConcreteStackBlock;
  v16[1] = 3254779904LL;
  v16[2] = sub_100043640;
  v16[3] = &unk_100719758;
  v16[4] = v18;
  v17 = a3;
  dispatch_source_set_cancel_handler((dispatch_source_t)v12, v16);
  v13 = self->writeSource;
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100043664;
  v14[3] = &unk_100719758;
  v14[4] = v18;
  v15 = a3;
  dispatch_source_set_cancel_handler((dispatch_source_t)v13, v14);
  self->socketFDBytesAvailable = 0;
  self->flags &= ~0x100u;
  dispatch_resume((dispatch_object_t)self->readSource);
  self->flags |= 0x280u;
  _Block_object_dispose(v18, 8);
  objc_destroyWeak(&v21);
  objc_destroyWeak(&v23);
  objc_destroyWeak(&location);
}
