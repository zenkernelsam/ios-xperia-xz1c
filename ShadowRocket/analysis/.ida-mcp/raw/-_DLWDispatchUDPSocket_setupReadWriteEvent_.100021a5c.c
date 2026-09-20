// -[DLWDispatchUDPSocket setupReadWriteEvent] @ 0x100021a5c size=0x1e0
void __cdecl -[DLWDispatchUDPSocket setupReadWriteEvent](DLWDispatchUDPSocket *self, SEL a2)
{
  uintptr_t socketFD; // x21
  OS_dispatch_queue *v4; // x20
  dispatch_source_t v5; // x21
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  uintptr_t v8; // x21
  OS_dispatch_queue *v9; // x20
  dispatch_source_t v10; // x21
  OS_dispatch_source *v11; // x20
  _QWORD v12[4]; // [xsp+8h] [xbp-98h] BYREF
  id v13; // [xsp+28h] [xbp-78h] BYREF
  _QWORD handler[4]; // [xsp+30h] [xbp-70h] BYREF
  id v15; // [xsp+50h] [xbp-50h] BYREF
  id location; // [xsp+58h] [xbp-48h] BYREF

  objc_initWeak(&location, self);
  socketFD = self->socketFD;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket queue](self, "queue"));
  v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, socketFD, 0, (dispatch_queue_t)v4);
  -[DLWDispatchUDPSocket setReadSource:](self, "setReadSource:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100021C60;
  handler[3] = &unk_100718478;
  objc_copyWeak(&v15, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v6, handler);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket readSource](self, "readSource"));
  dispatch_resume((dispatch_object_t)v7);
  objc_release(v7);
  v8 = self->socketFD;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket queue](self, "queue"));
  v10 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_write, v8, 0, (dispatch_queue_t)v9);
  -[DLWDispatchUDPSocket setWriteSource:](self, "setWriteSource:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDispatchUDPSocket writeSource](self, "writeSource"));
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_100021D08;
  v12[3] = &unk_100718478;
  objc_copyWeak(&v13, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v11, v12);
  objc_release(v11);
  self->flags = self->flags & 0xFFFFFFF8 | 6;
  objc_destroyWeak(&v13);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
}