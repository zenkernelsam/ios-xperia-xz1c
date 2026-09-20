// -[DLWKcpSession setupReadWriteEvent] @ 0x10016c9c8 size=0x1d0
void __cdecl -[DLWKcpSession setupReadWriteEvent](DLWKcpSession *self, SEL a2)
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
  _QWORD v12[5]; // [xsp+0h] [xbp-90h] BYREF
  _QWORD handler[5]; // [xsp+28h] [xbp-68h] BYREF

  socketFD = self->socketFD;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_read, socketFD, 0, (dispatch_queue_t)v4);
  -[DLWKcpSession setReadSource:](self, "setReadSource:", v5);
  objc_release(v5);
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_10016CBC4;
  handler[3] = &unk_10071CCF0;
  handler[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v6, handler);
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession readSource](self, "readSource"));
  dispatch_resume((dispatch_object_t)v7);
  objc_release(v7);
  v8 = self->socketFD;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v10 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_write, v8, 0, (dispatch_queue_t)v9);
  -[DLWKcpSession setWriteSource:](self, "setWriteSource:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWKcpSession writeSource](self, "writeSource"));
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10016CC48;
  v12[3] = &unk_10071CCF0;
  v12[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v11, v12);
  objc_release(v11);
  self->flags = self->flags & 0xFFFFFFF1 | 0xC;
  if ( -[GCDLinkedListQueue count](self->pendingPackets, "count") )
  {
    if ( (self->flags & 0x100) == 0 )
      -[DLWKcpSession waitForSocketWritable](self, "waitForSocketWritable");
  }
}