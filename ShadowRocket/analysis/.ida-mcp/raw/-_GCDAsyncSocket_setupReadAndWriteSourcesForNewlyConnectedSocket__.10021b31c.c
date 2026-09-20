// -[GCDAsyncSocket setupReadAndWriteSourcesForNewlyConnectedSocket:] @ 0x10021b31c
void __cdecl -[GCDAsyncSocket setupReadAndWriteSourcesForNewlyConnectedSocket:](GCDAsyncSocket *self, SEL a2, int a3)
{
  uintptr_t v5; // x21
  OS_dispatch_source *v6; // x0
  OS_dispatch_source *readSource; // x8
  OS_dispatch_source *v8; // x0
  OS_dispatch_source *writeSource; // x8
  GCDAsyncSocket *v10; // x0
  OS_dispatch_source *v11; // x21
  GCDAsyncSocket *v12; // x22
  OS_dispatch_source *v13; // x23
  GCDAsyncSocket *v14; // x21
  OS_dispatch_source *v15; // x0
  OS_dispatch_source *v16; // x0
  _QWORD v17[5]; // [xsp+0h] [xbp-120h] BYREF
  int v18; // [xsp+28h] [xbp-F8h]
  char v19; // [xsp+2Ch] [xbp-F4h]
  _QWORD v20[5]; // [xsp+30h] [xbp-F0h] BYREF
  int v21; // [xsp+58h] [xbp-C8h]
  char v22; // [xsp+5Ch] [xbp-C4h]
  _QWORD v23[3]; // [xsp+60h] [xbp-C0h] BYREF
  int v24; // [xsp+78h] [xbp-A8h]
  _QWORD v25[4]; // [xsp+80h] [xbp-A0h] BYREF
  id v26; // [xsp+A0h] [xbp-80h]
  _QWORD handler[4]; // [xsp+A8h] [xbp-78h] BYREF
  GCDAsyncSocket *v28; // [xsp+C8h] [xbp-58h]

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
  v10 = objc_retain(self);
  v11 = self->readSource;
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_10021B50C;
  handler[3] = &unk_100718448;
  v12 = objc_retain(v10);
  v28 = v12;
  dispatch_source_set_event_handler((dispatch_source_t)v11, handler);
  v13 = self->writeSource;
  v25[0] = _NSConcreteStackBlock;
  v25[1] = 3254779904LL;
  v25[2] = sub_10021B564;
  v25[3] = &unk_100718448;
  v26 = v12;
  v14 = objc_retain(v12);
  dispatch_source_set_event_handler((dispatch_source_t)v13, v25);
  v23[0] = 0;
  v23[1] = v23;
  v23[2] = 0x2020000000LL;
  v24 = 2;
  LODWORD(v13) = (LOBYTE(v14->config) >> 4) & 1;
  v15 = self->readSource;
  v20[0] = _NSConcreteStackBlock;
  v20[1] = 3254779904LL;
  v20[2] = sub_10021B5A4;
  v20[3] = &unk_10071E478;
  v20[4] = v23;
  v22 = (char)v13;
  v21 = a3;
  dispatch_source_set_cancel_handler((dispatch_source_t)v15, v20);
  v16 = self->writeSource;
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_10021B5FC;
  v17[3] = &unk_10071E478;
  v17[4] = v23;
  v19 = (char)v13;
  v18 = a3;
  dispatch_source_set_cancel_handler((dispatch_source_t)v16, v17);
  v14->socketFDBytesAvailable = 0;
  v14->flags &= ~0x100u;
  dispatch_resume((dispatch_object_t)self->readSource);
  v14->flags |= 0x280u;
  _Block_object_dispose(v23, 8);
  objc_release(v26);
  objc_release(v28);
  objc_release(v14);
}
