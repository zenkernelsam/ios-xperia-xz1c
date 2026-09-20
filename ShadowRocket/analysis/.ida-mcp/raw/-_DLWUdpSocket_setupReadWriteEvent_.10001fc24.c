// -[DLWUdpSocket setupReadWriteEvent] @ 0x10001fc24
void __cdecl -[DLWUdpSocket setupReadWriteEvent](DLWUdpSocket *self, SEL a2)
{
  uintptr_t socketFD; // x20
  OS_dispatch_queue *v4; // x21
  dispatch_source_t v5; // x20
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  uintptr_t v8; // x20
  OS_dispatch_queue *v9; // x21
  dispatch_source_t v10; // x20
  OS_dispatch_source *v11; // x20
  _QWORD v12[5]; // [xsp+0h] [xbp-90h] BYREF
  _QWORD handler[5]; // [xsp+28h] [xbp-68h] BYREF

  socketFD = self->socketFD;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, socketFD, 0, (dispatch_queue_t)v4);
  -[DLWUdpSocket setReadSource:](self, "setReadSource:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_10001FDBC;
  handler[3] = &unk_100718448;
  handler[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v6, handler);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket readSource](self, "readSource"));
  dispatch_resume((dispatch_object_t)v7);
  objc_release(v7);
  v8 = self->socketFD;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  v10 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_write, v8, 0, (dispatch_queue_t)v9);
  -[DLWUdpSocket setWriteSource:](self, "setWriteSource:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket writeSource](self, "writeSource"));
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10001FE68;
  v12[3] = &unk_100718448;
  v12[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v11, v12);
  objc_release(v11);
  self->flags = self->flags & 0xFFFFFFFC | 2;
}
