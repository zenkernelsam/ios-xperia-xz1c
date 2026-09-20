// -[GCDAsyncUdpSocket setupSendAndReceiveSourcesForSocket6] @ 0x100225908
void __cdecl -[GCDAsyncUdpSocket setupSendAndReceiveSourcesForSocket6](GCDAsyncUdpSocket *self, SEL a2)
{
  OS_dispatch_source *v3; // x0
  OS_dispatch_source *send6Source; // x8
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *receive6Source; // x8
  OS_dispatch_source *v7; // x0
  OS_dispatch_source *v8; // x0
  int socket6FD; // w22
  OS_dispatch_source *v10; // x0
  OS_dispatch_source *v11; // x0
  _QWORD v12[5]; // [xsp+0h] [xbp-110h] BYREF
  int v13; // [xsp+28h] [xbp-E8h]
  _QWORD v14[5]; // [xsp+30h] [xbp-E0h] BYREF
  int v15; // [xsp+58h] [xbp-B8h]
  _QWORD v16[3]; // [xsp+60h] [xbp-B0h] BYREF
  int v17; // [xsp+78h] [xbp-98h]
  _QWORD v18[5]; // [xsp+80h] [xbp-90h] BYREF
  _QWORD handler[5]; // [xsp+A8h] [xbp-68h] BYREF

  v3 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_write,
                               self->socket6FD,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  send6Source = self->send6Source;
  self->send6Source = v3;
  objc_release(send6Source);
  v5 = (OS_dispatch_source *)dispatch_source_create(
                               (dispatch_source_type_t)&_dispatch_source_type_read,
                               self->socket6FD,
                               0,
                               (dispatch_queue_t)self->socketQueue);
  receive6Source = self->receive6Source;
  self->receive6Source = v5;
  objc_release(receive6Source);
  v7 = self->send6Source;
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100225A8C;
  handler[3] = &unk_100718448;
  handler[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v7, handler);
  v8 = self->receive6Source;
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_100225AF4;
  v18[3] = &unk_100718448;
  v18[4] = self;
  dispatch_source_set_event_handler((dispatch_source_t)v8, v18);
  v16[0] = 0;
  v16[1] = v16;
  v16[2] = 0x2020000000LL;
  v17 = 2;
  socket6FD = self->socket6FD;
  v10 = self->send6Source;
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100225B4C;
  v14[3] = &unk_100719758;
  v14[4] = v16;
  v15 = socket6FD;
  dispatch_source_set_cancel_handler((dispatch_source_t)v10, v14);
  v11 = self->receive6Source;
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_100225B70;
  v12[3] = &unk_100719758;
  v12[4] = v16;
  v13 = socket6FD;
  dispatch_source_set_cancel_handler((dispatch_source_t)v11, v12);
  self->socket6FDBytesAvailable = 0;
  self->flags |= 0x2A00u;
  _Block_object_dispose(v16, 8);
}
